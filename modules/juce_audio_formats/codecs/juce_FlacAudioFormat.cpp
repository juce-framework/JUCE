/*
  ==============================================================================

   This file is part of the JUCE framework.
   Copyright (c) Raw Material Software Limited

   JUCE is an open source framework subject to commercial or open source
   licensing.

   By downloading, installing, or using the JUCE framework, or combining the
   JUCE framework with any other source code, object code, content or any other
   copyrightable work, you agree to the terms of the JUCE End User Licence
   Agreement, and all incorporated terms including the JUCE Privacy Policy and
   the JUCE Website Terms of Service, as applicable, which will bind you. If you
   do not agree to the terms of these agreements, we will not license the JUCE
   framework to you, and you must discontinue the installation or download
   process and cease use of the JUCE framework.

   JUCE End User Licence Agreement: https://juce.com/legal/juce-9-licence/
   JUCE Privacy Policy: https://juce.com/juce-privacy-policy
   JUCE Website Terms of Service: https://juce.com/juce-website-terms-of-service/

   Or:

   You may also use this code under the terms of the AGPLv3:
   https://www.gnu.org/licenses/agpl-3.0.en.html

   THE JUCE FRAMEWORK IS PROVIDED "AS IS" WITHOUT ANY WARRANTY, AND ALL
   WARRANTIES, WHETHER EXPRESSED OR IMPLIED, INCLUDING WARRANTY OF
   MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE, ARE DISCLAIMED.

  ==============================================================================
*/

namespace juce
{

#if JUCE_USE_FLAC

#define FLAC__NO_DLL 1

#if ! defined (JUCE_INCLUDE_FLAC_CODE) || JUCE_INCLUDE_FLAC_CODE
 extern "C"
 {
     #include "flac/all.h"
 }
#else
 extern "C"
 {
     #include JUCE_FLAC_INCLUDE_PATH
 }
#endif

//==============================================================================
static const char* const flacFormatName = "FLAC file";

template <typename Item>
auto emptyRange (Item item) { return Range<Item>::emptyRange (item); }

//==============================================================================
class FlacReader final : public AudioFormatReader
{
public:
    FlacReader (InputStream* in)  : AudioFormatReader (in, flacFormatName)
    {
        lengthInSamples = 0;
        decoder = FLAC__stream_decoder_new();

        FLAC__stream_decoder_set_metadata_respond (decoder, FLAC__METADATA_TYPE_VORBIS_COMMENT);

        ok = FLAC__stream_decoder_init_stream (decoder,
                                               readCallback_, seekCallback_, tellCallback_, lengthCallback_,
                                               eofCallback_, writeCallback_, metadataCallback_, errorCallback_,
                                               this) == FLAC__STREAM_DECODER_INIT_STATUS_OK;

        if (ok)
        {
            FLAC__stream_decoder_process_until_end_of_metadata (decoder);

            if (lengthInSamples == 0 && sampleRate > 0)
            {
                // the length hasn't been stored in the metadata, so we'll need to
                // work it out the length the hard way, by scanning the whole file
                scanningForLength = true;
                FLAC__stream_decoder_process_until_end_of_stream (decoder);
                scanningForLength = false;
                auto tempLength = lengthInSamples;

                FLAC__stream_decoder_reset (decoder);
                FLAC__stream_decoder_process_until_end_of_metadata (decoder);
                lengthInSamples = tempLength;
            }
        }
    }

    ~FlacReader() override
    {
        FLAC__stream_decoder_delete (decoder);
    }

    void useMetadata (const FLAC__StreamMetadata_StreamInfo& info)
    {
        sampleRate = info.sample_rate;
        bitsPerSample = info.bits_per_sample;
        lengthInSamples = (unsigned int) info.total_samples;
        numChannels = info.channels;

        reservoir.setSize ((int) numChannels, 2 * (int) info.max_blocksize, false, false, true);
    }

    void useMetadata (const FLAC__StreamMetadata_VorbisComment& comments)
    {
        for (const auto& entry : Span { comments.comments, comments.num_comments })
        {
            const auto text = String::fromUTF8 (reinterpret_cast<const char*> (entry.entry), (int) entry.length);

            if (const auto separator = text.indexOfChar ('='); separator > 0)
                metadataValues.set (text.substring (0, separator), text.substring (separator + 1));
        }
    }

    bool readSampleData (ChannelsSlice& destChannels, int64 startSampleInFile) override
    {
        if (! ok)
            return false;

        const auto getBufferedRange = [this] { return bufferedRange; };

        const auto readFromReservoir = [this, &destChannels] (const Range<int64> rangeToRead)
        {
            destChannels.writeSamplesFrom (ConstChannelsSlice { Span<const int* const> (reinterpret_cast<const int* const*> (reservoir.getArrayOfReadPointers()),
                                                                                        (size_t) reservoir.getNumChannels()),
                                                                reservoir.getNumSamples() }
                .advanced (rangeToRead.getStart() - bufferedRange.getStart())
                .withClampedLengthInFrames (rangeToRead.getLength()));
        };

        const auto fillReservoir = [this] (const int64 requestedStart)
        {
            if (requestedStart >= lengthInSamples)
            {
                bufferedRange = emptyRange (requestedStart);
                return;
            }

            const auto readNextFrame = [this]
            {
                bufferedRange = emptyRange (bufferedRange.getEnd());
                FLAC__stream_decoder_process_single (decoder);
            };

            if (requestedStart < bufferedRange.getStart()
                || jmax (bufferedRange.getEnd(), bufferedRange.getStart() + (int64) 511) < requestedStart)
            {
                // Starting the reservoir a little before the requested position means that
                // a short step backwards doesn't need another seek
                bufferedRange = emptyRange (requestedStart & ~511);
                FLAC__stream_decoder_seek_absolute (decoder, (FLAC__uint64) bufferedRange.getStart());
            }
            else
            {
                readNextFrame();
            }

            // The reservoir must hold the requested position unless the stream has ended,
            // but a frame may end before that position
            while (! bufferedRange.isEmpty() && bufferedRange.getEnd() <= requestedStart)
                readNextFrame();
        };

        Reservoir::doBufferedRead (Range<int64> { startSampleInFile, startSampleInFile + destChannels.getNumFramesRemaining() },
                                   getBufferedRange,
                                   readFromReservoir,
                                   fillReservoir);

        return true;
    }

    void useSamples (const FLAC__int32* const buffer[], int numChannelsInFrame, int numSamples)
    {
        if (scanningForLength)
        {
            lengthInSamples += numSamples;
        }
        else
        {
            if (numSamples > reservoir.getNumSamples())
                reservoir.setSize ((int) numChannels, numSamples, false, false, true);

            auto bitsToShift = 32 - bitsPerSample;

            for (int i = 0; i < (int) numChannels; ++i)
            {
                // A frame may hold fewer channels than the stream header declares
                if (auto* src = i < numChannelsInFrame ? buffer[i] : nullptr)
                {
                    auto* dest = reinterpret_cast<int*> (reservoir.getWritePointer (i));

                    for (int j = 0; j < numSamples; ++j)
                        dest[j] = src[j] << bitsToShift;
                }
                else
                {
                    reservoir.clear (i, 0, numSamples);
                }
            }

            bufferedRange.setLength (numSamples);
        }
    }

    //==============================================================================
    static FLAC__StreamDecoderReadStatus readCallback_ (const FLAC__StreamDecoder*, FLAC__byte buffer[], size_t* bytes, void* client_data)
    {
        *bytes = (size_t) static_cast<const FlacReader*> (client_data)->input->read (buffer, (int) *bytes);
        return FLAC__STREAM_DECODER_READ_STATUS_CONTINUE;
    }

    static FLAC__StreamDecoderSeekStatus seekCallback_ (const FLAC__StreamDecoder*, FLAC__uint64 absolute_byte_offset, void* client_data)
    {
        static_cast<const FlacReader*> (client_data)->input->setPosition ((int) absolute_byte_offset);
        return FLAC__STREAM_DECODER_SEEK_STATUS_OK;
    }

    static FLAC__StreamDecoderTellStatus tellCallback_ (const FLAC__StreamDecoder*, FLAC__uint64* absolute_byte_offset, void* client_data)
    {
        *absolute_byte_offset = (uint64) static_cast<const FlacReader*> (client_data)->input->getPosition();
        return FLAC__STREAM_DECODER_TELL_STATUS_OK;
    }

    static FLAC__StreamDecoderLengthStatus lengthCallback_ (const FLAC__StreamDecoder*, FLAC__uint64* stream_length, void* client_data)
    {
        *stream_length = (uint64) static_cast<const FlacReader*> (client_data)->input->getTotalLength();
        return FLAC__STREAM_DECODER_LENGTH_STATUS_OK;
    }

    static FLAC__bool eofCallback_ (const FLAC__StreamDecoder*, void* client_data)
    {
        return static_cast<const FlacReader*> (client_data)->input->isExhausted();
    }

    static FLAC__StreamDecoderWriteStatus writeCallback_ (const FLAC__StreamDecoder*,
                                                          const FLAC__Frame* frame,
                                                          const FLAC__int32* const buffer[],
                                                          void* client_data)
    {
        static_cast<FlacReader*> (client_data)->useSamples (buffer, (int) frame->header.channels, (int) frame->header.blocksize);
        return FLAC__STREAM_DECODER_WRITE_STATUS_CONTINUE;
    }

    static void metadataCallback_ (const FLAC__StreamDecoder*,
                                   const FLAC__StreamMetadata* metadata,
                                   void* client_data)
    {
        auto& reader = *static_cast<FlacReader*> (client_data);

        if (metadata->type == FLAC__METADATA_TYPE_STREAMINFO)
            reader.useMetadata (metadata->data.stream_info);
        else if (metadata->type == FLAC__METADATA_TYPE_VORBIS_COMMENT)
            reader.useMetadata (metadata->data.vorbis_comment);
    }

    static void errorCallback_ (const FLAC__StreamDecoder*, FLAC__StreamDecoderErrorStatus, void*)
    {
    }

private:
    FLAC__StreamDecoder* decoder;
    AudioBuffer<float> reservoir;
    Range<int64> bufferedRange;
    bool ok = false, scanningForLength = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FlacReader)
};


//==============================================================================
class FlacWriter final : public AudioFormatWriter
{
public:
    FlacWriter (OutputStream* out, double rate, uint32 numChans, uint32 bits, int qualityOptionIndex, uint32 blockSize = 0)
        : AudioFormatWriter (out, flacFormatName, rate, numChans, bits),
          streamStartPos (output != nullptr ? jmax (output->getPosition(), 0ll) : 0ll)
    {
        encoder = FLAC__stream_encoder_new();

        if (qualityOptionIndex > 0)
            FLAC__stream_encoder_set_compression_level (encoder, (uint32) jmin (8, qualityOptionIndex));

        FLAC__stream_encoder_set_do_mid_side_stereo (encoder, numChannels == 2);
        FLAC__stream_encoder_set_loose_mid_side_stereo (encoder, numChannels == 2);
        FLAC__stream_encoder_set_channels (encoder, numChannels);
        FLAC__stream_encoder_set_bits_per_sample (encoder, jmin ((unsigned int) 24, bitsPerSample));
        FLAC__stream_encoder_set_sample_rate (encoder, (unsigned int) sampleRate);
        FLAC__stream_encoder_set_blocksize (encoder, blockSize);
        FLAC__stream_encoder_set_do_escape_coding (encoder, true);

        ok = FLAC__stream_encoder_init_stream (encoder,
                                               encodeWriteCallback, encodeSeekCallback,
                                               encodeTellCallback, encodeMetadataCallback,
                                               this) == FLAC__STREAM_ENCODER_INIT_STATUS_OK;
    }

    ~FlacWriter() override
    {
        if (ok)
        {
            FLAC__stream_encoder_finish (encoder);
            output->flush();
        }
        else
        {
            output = nullptr; // to stop the base class deleting this, as it needs to be returned
                              // to the caller of createWriter()
        }

        FLAC__stream_encoder_delete (encoder);
    }

    //==============================================================================
    bool writeSampleData (ConstChannelsSlice& source) override
    {
        if (! ok)
            return false;

        const auto numSamples = (int) source.getNumFramesRemaining();
        const auto numSamplesPerChannel = (size_t) numSamples;

        writeBuffer.resize (numChannels * numSamplesPerChannel);
        writeChannels.resize (numChannels);

        for (auto [index, channel] : enumerate (writeChannels, size_t{}))
            channel = writeBuffer.data() + index * numSamplesPerChannel;

        source.readSamplesInto ({ Span<int* const> (writeChannels.data(), writeChannels.size()), numSamples });

        if (const auto bitsToShift = 32 - (int) bitsPerSample; bitsToShift > 0)
            for (auto& sample : writeBuffer)
                sample >>= bitsToShift;

        return FLAC__stream_encoder_process (encoder, (const FLAC__int32**) writeChannels.data(), (unsigned) numSamples) != 0;
    }

    bool writeData (const void* const data, const int size) const
    {
        return output->write (data, (size_t) size);
    }

    static void packUint32 (FLAC__uint32 val, FLAC__byte* b, const int bytes)
    {
        b += bytes;

        for (int i = 0; i < bytes; ++i)
        {
            *(--b) = (FLAC__byte) (val & 0xff);
            val >>= 8;
        }
    }

    void writeMetaData (const FLAC__StreamMetadata* metadata)
    {
        auto& info = metadata->data.stream_info;

        unsigned char buffer[FLAC__STREAM_METADATA_STREAMINFO_LENGTH];
        const unsigned int channelsMinus1 = info.channels - 1;
        const unsigned int bitsMinus1 = info.bits_per_sample - 1;

        packUint32 (info.min_blocksize, buffer, 2);
        packUint32 (info.max_blocksize, buffer + 2, 2);
        packUint32 (info.min_framesize, buffer + 4, 3);
        packUint32 (info.max_framesize, buffer + 7, 3);
        buffer[10] = (uint8) ((info.sample_rate >> 12) & 0xff);
        buffer[11] = (uint8) ((info.sample_rate >> 4) & 0xff);
        buffer[12] = (uint8) (((info.sample_rate & 0x0f) << 4) | (channelsMinus1 << 1) | (bitsMinus1 >> 4));
        buffer[13] = (FLAC__byte) (((bitsMinus1 & 0x0f) << 4) | (unsigned int) ((info.total_samples >> 32) & 0x0f));
        packUint32 ((FLAC__uint32) info.total_samples, buffer + 14, 4);
        memcpy (buffer + 18, info.md5sum, 16);

        [[maybe_unused]] const bool seekOk = output->setPosition (streamStartPos + 4);

        // if this fails, you've given it an output stream that can't seek! It needs
        // to be able to seek back to write the header
        jassert (seekOk);

        output->writeIntBigEndian (FLAC__STREAM_METADATA_STREAMINFO_LENGTH);
        output->write (buffer, FLAC__STREAM_METADATA_STREAMINFO_LENGTH);
    }

    //==============================================================================
    static FLAC__StreamEncoderWriteStatus encodeWriteCallback (const FLAC__StreamEncoder*,
                                                               const FLAC__byte buffer[],
                                                               size_t bytes,
                                                               unsigned int /*samples*/,
                                                               unsigned int /*current_frame*/,
                                                               void* client_data)
    {
        return static_cast<FlacWriter*> (client_data)->writeData (buffer, (int) bytes)
                ? FLAC__STREAM_ENCODER_WRITE_STATUS_OK
                : FLAC__STREAM_ENCODER_WRITE_STATUS_FATAL_ERROR;
    }

    static FLAC__StreamEncoderSeekStatus encodeSeekCallback (const FLAC__StreamEncoder*, FLAC__uint64, void*)
    {
        return FLAC__STREAM_ENCODER_SEEK_STATUS_UNSUPPORTED;
    }

    static FLAC__StreamEncoderTellStatus encodeTellCallback (const FLAC__StreamEncoder*, FLAC__uint64* absolute_byte_offset, void* client_data)
    {
        if (client_data == nullptr)
            return FLAC__STREAM_ENCODER_TELL_STATUS_UNSUPPORTED;

        *absolute_byte_offset = (FLAC__uint64) static_cast<FlacWriter*> (client_data)->output->getPosition();
        return FLAC__STREAM_ENCODER_TELL_STATUS_OK;
    }

    static void encodeMetadataCallback (const FLAC__StreamEncoder*, const FLAC__StreamMetadata* metadata, void* client_data)
    {
        static_cast<FlacWriter*> (client_data)->writeMetaData (metadata);
    }

    bool ok = false;

private:
    FLAC__StreamEncoder* encoder;
    int64 streamStartPos;
    std::vector<int> writeBuffer;
    std::vector<int*> writeChannels;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FlacWriter)
};


//==============================================================================
FlacAudioFormat::FlacAudioFormat()  : AudioFormat (flacFormatName, ".flac") {}
FlacAudioFormat::~FlacAudioFormat() {}

Array<int> FlacAudioFormat::getPossibleSampleRates()
{
    return { 8000, 11025, 12000, 16000, 22050, 32000, 44100, 48000,
             88200, 96000, 176400, 192000, 352800, 384000 };
}

Array<int> FlacAudioFormat::getPossibleBitDepths()
{
    return { 16, 24 };
}

bool FlacAudioFormat::canDoStereo()     { return true; }
bool FlacAudioFormat::canDoMono()       { return true; }
bool FlacAudioFormat::isCompressed()    { return true; }

AudioFormatReader* FlacAudioFormat::createReaderFor (InputStream* in, const bool deleteStreamIfOpeningFails)
{
    std::unique_ptr<FlacReader> r (new FlacReader (in));

    if (r->sampleRate > 0)
        return r.release();

    if (! deleteStreamIfOpeningFails)
        r->input = nullptr;

    return nullptr;
}

std::unique_ptr<AudioFormatWriter> FlacAudioFormat::createWriterFor (std::unique_ptr<OutputStream>& streamToWriteTo,
                                                                     const AudioFormatWriterOptions& options)
{
    if (streamToWriteTo == nullptr || ! getPossibleBitDepths().contains (options.getBitsPerSample()))
        return nullptr;

    auto writer = std::make_unique<FlacWriter> (std::exchange (streamToWriteTo, {}).release(),
                                                options.getSampleRate(),
                                                (uint32) options.getNumChannels(),
                                                (uint32) options.getBitsPerSample(),
                                                options.getQualityOptionIndex());

    if (! writer->ok)
        return nullptr;

    return writer;
}

StringArray FlacAudioFormat::getQualityOptions()
{
    return { "0 (Fastest)", "1", "2", "3", "4", "5 (Default)","6", "7", "8 (Highest quality)" };
}

//==============================================================================
#if JUCE_UNIT_TESTS

struct FlacAudioFormatTests final : public UnitTest
{
    FlacAudioFormatTests()  : UnitTest ("FLAC audio format tests", UnitTestCategories::audio) {}

    void runTest() override
    {
        testCase ("Channels that the stream header declares but the frames lack are silent", [&]
        {
            expectChannelsMissingFromFramesAreSilent (0);
        });

        testCase ("Channels that the frames lack are silent after a seek", [&]
        {
            // A read that starts inside a frame makes the decoder seek
            expectChannelsMissingFromFramesAreSilent (1000);
        });

        // A seek is rounded down to 512 samples, so these are shorter than that, not a
        // multiple of it, and the encoder's default
        constexpr int blockSizes[] { 192, 1152, 4096 };

        testCase ("A read that seeks returns the same samples as a sequential read", [&]
        {
            // Every step backwards makes the decoder seek
            for (const auto blockSize : blockSizes)
                expectReadsMatchSequentialRead (blockSize, -100);
        });

        testCase ("A read a short way ahead of the last one returns the same samples as a sequential read", [&]
        {
            // A step forwards that is this short is decoded without seeking
            for (const auto blockSize : blockSizes)
                expectReadsMatchSequentialRead (blockSize, 300);
        });
    }

    void expectChannelsMissingFromFramesAreSilent (int64 readStart)
    {
        constexpr auto numSamplesInFile = 16384;
        constexpr auto numSamplesToRead = 512;
        constexpr auto amplitude = 0.5f;

        FlacAudioFormat format;
        MemoryBlock mono;

        {
            std::unique_ptr<OutputStream> out = std::make_unique<MemoryOutputStream> (mono, false);
            auto writer = format.createWriterFor (out, AudioFormatWriterOptions{}.withSampleRate (44100)
                                                                                 .withNumChannels (1)
                                                                                 .withBitsPerSample (16));
            AudioBuffer<float> source (1, numSamplesInFile);

            for (int i = 0; i < numSamplesInFile; ++i)
                source.setSample (0, i, amplitude * std::sin ((float) i * 0.1f));

            expect (writer != nullptr && writer->writeFromAudioSampleBuffer (source, 0, numSamplesInFile));
        }

        const auto read = [&] (const MemoryBlock& data, int expectedNumChannels) -> AudioBuffer<float>
        {
            const auto reader = rawToUniquePtr (format.createReaderFor (new MemoryInputStream (data, false), true));
            expect (reader != nullptr);

            if (reader == nullptr)
                return {};

            expectEquals ((int) reader->numChannels, expectedNumChannels);

            AudioBuffer<float> buffer ((int) reader->numChannels, numSamplesToRead);
            expect (reader->read (&buffer, 0, numSamplesToRead, readStart, true, true));
            return buffer;
        };

        const auto expected = read (mono, 1);
        expectEquals (expected.getNumSamples(), numSamplesToRead);

        if (expected.getNumSamples() != numSamplesToRead)
            return;

        expect (amplitude * 0.5f < expected.getMagnitude (0, numSamplesToRead));

        for (const auto numDeclaredChannels : { 2, 8 })
        {
            // The stream header holds one less than the channel count in bits 1 to 3 of this byte
            auto data = mono;
            auto& channelByte = static_cast<uint8*> (data.getData())[20];
            channelByte = (uint8) ((channelByte & ~0x0e) | ((numDeclaredChannels - 1) << 1));

            const auto buffer = read (data, numDeclaredChannels);
            expectEquals (buffer.getNumSamples(), numSamplesToRead);

            if (buffer.getNumSamples() != numSamplesToRead)
                continue;

            expect (std::equal (buffer.getReadPointer (0),
                                buffer.getReadPointer (0) + numSamplesToRead,
                                expected.getReadPointer (0)));

            for (int channel = 1; channel < buffer.getNumChannels(); ++channel)
                expectEquals (buffer.getMagnitude (channel, 0, numSamplesToRead), 0.0f);
        }
    }

    void expectReadsMatchSequentialRead (int blockSize, int step)
    {
        constexpr auto numSamplesInFile = 16384;
        constexpr auto numSamplesToRead = 16;

        MemoryBlock data;

        {
            FlacWriter writer (new MemoryOutputStream (data, false), 44100.0, 1, 16, 0, (uint32) blockSize);
            AudioBuffer<float> source (1, numSamplesInFile);

            // No sample is zero, so a read that returns silence can't match
            for (int i = 0; i < numSamplesInFile; ++i)
                source.setSample (0, i, 0.25f + 0.5f * (float) i / (float) numSamplesInFile
                                              + 0.1f * std::sin ((float) i * 0.1f));

            expect (writer.ok && writer.writeFromAudioSampleBuffer (source, 0, numSamplesInFile));
        }

        FlacAudioFormat format;

        const auto createReader = [&]
        {
            return rawToUniquePtr (format.createReaderFor (new MemoryInputStream (data, false), true));
        };

        const auto sequentialReader = createReader();
        const auto reader = createReader();
        expect (sequentialReader != nullptr && reader != nullptr);

        if (sequentialReader == nullptr || reader == nullptr)
            return;

        AudioBuffer<float> expected (1, numSamplesInFile);
        expect (sequentialReader->read (&expected, 0, numSamplesInFile, 0, true, true));
        expect (0.1f < expected.findMinMax (0, 0, numSamplesInFile).getStart());

        AudioBuffer<float> buffer (1, numSamplesToRead);
        const Range<int> readStarts { 0, numSamplesInFile - numSamplesToRead + 1 };

        for (auto start = step < 0 ? readStarts.getEnd() - 1 : 0; readStarts.contains (start); start += step)
        {
            expect (reader->read (&buffer, 0, numSamplesToRead, start, true, true));
            expect (std::equal (buffer.getReadPointer (0),
                                buffer.getReadPointer (0) + numSamplesToRead,
                                expected.getReadPointer (0, start)));
        }
    }
};

static const FlacAudioFormatTests flacAudioFormatTests;

#endif

#endif

} // namespace juce
