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

AudioFormatWriter::AudioFormatWriter (OutputStream* const out,
                                      const String& formatName_,
                                      const double rate,
                                      const unsigned int numChannels_,
                                      const unsigned int bitsPerSample_)
  : sampleRate (rate),
    numChannels (numChannels_),
    bitsPerSample (bitsPerSample_),
    usesFloatingPointData (false),
    channelLayout (AudioChannelSet::canonicalChannelSet (static_cast<int> (numChannels_))),
    output (out),
    formatName (formatName_)
{
}

AudioFormatWriter::AudioFormatWriter (OutputStream* const out,
                                      const String& formatName_,
                                      const double rate,
                                      const AudioChannelSet& channelLayout_,
                                      const unsigned int bitsPerSample_)
  : sampleRate (rate),
    numChannels (static_cast<unsigned int> (channelLayout_.size())),
    bitsPerSample (bitsPerSample_),
    usesFloatingPointData (false),
    channelLayout (channelLayout_),
    output (out),
    formatName (formatName_)
{
}

AudioFormatWriter::~AudioFormatWriter()
{
    delete output;
}

bool AudioFormatWriter::writeSampleData (ConstChannelsSlice& source)
{
    // Subclasses must override either writeSampleData() or the deprecated write()
    if (isInsideDefaultWriteSampleData)
    {
        jassertfalse;
        return false;
    }

    const ScopedValueSetter<bool> scope (isInsideDefaultWriteSampleData, true);

    constexpr int bufferSize = 4096;
    const auto numSourceChannels = source.getNumChannels();

    legacyWriteBuffer.resize ((size_t) bufferSize * numSourceChannels);
    legacyWriteChannels.resize (numSourceChannels + 1);
    legacyWriteChannels.back() = nullptr;

    for (size_t i = 0; i < numSourceChannels; ++i)
        legacyWriteChannels[i] = legacyWriteBuffer.data() + (size_t) bufferSize * i;

    while (source.getNumFramesRemaining() > 0)
    {
        const auto numThisTime = (int) jmin (source.getNumFramesRemaining(), (int64) bufferSize);

        if (usesFloatingPointData)
            source.readSamplesInto ({ Span<float* const> (reinterpret_cast<float* const*> (legacyWriteChannels.data()), numSourceChannels), numThisTime });
        else
            source.readSamplesInto ({ Span<int* const> (legacyWriteChannels.data(), numSourceChannels), numThisTime });

        JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
        const auto ok = write (const_cast<const int**> (legacyWriteChannels.data()), numThisTime);
        JUCE_END_IGNORE_DEPRECATION_WARNINGS

        if (! ok)
            return false;
    }

    return true;
}

bool AudioFormatWriter::write (const int** samplesToWrite, int numSamples)
{
    jassert (samplesToWrite != nullptr);

    size_t numSourceChannels = 0;

    while (samplesToWrite[numSourceChannels] != nullptr)
        ++numSourceChannels;

    if (usesFloatingPointData)
    {
        ConstChannelsSlice source (Span<const float* const> (reinterpret_cast<const float* const*> (samplesToWrite), numSourceChannels),
                                   jmax (0, numSamples));
        return writeSampleData (source);
    }

    ConstChannelsSlice source (Span<const int* const> (samplesToWrite, numSourceChannels), jmax (0, numSamples));
    return writeSampleData (source);
}

template <typename SampleType>
static bool writeFromAudioReaderImpl (AudioFormatWriter& writer,
                                      AudioFormatReader& reader,
                                      int64 startSample,
                                      int64 numSamplesToRead,
                                      int numChannels)
{
    constexpr int preferredBufferSize = 16384;
    constexpr int maxBufferedSamples = 1 << 20;
    const auto bufferSize = jlimit (1, preferredBufferSize, maxBufferedSamples / jmax (1, numChannels));
    const auto bufferSizePerChannel = (size_t) bufferSize;
    const auto numChannelsToCopy = (size_t) numChannels;

    std::vector<SampleType> tempBuffer (bufferSizePerChannel * numChannelsToCopy);
    std::vector<SampleType*> channels (numChannelsToCopy);

    for (auto [index, channel] : enumerate (channels, size_t{}))
        channel = tempBuffer.data() + bufferSizePerChannel * index;

    const auto read = [&] (int numToDo)
    {
        if constexpr (std::is_same_v<SampleType, float>)
            return reader.read (channels.data(), numChannels, startSample, numToDo);
        else
            return reader.read (channels.data(), numChannels, startSample, numToDo, false);
    };

    while (numSamplesToRead > 0)
    {
        const auto numToDo = (int) jmin (numSamplesToRead, (int64) bufferSize);

        if (! read (numToDo))
            return false;

        ConstChannelsSlice source (Span<const SampleType* const> (channels.data(), channels.size()), numToDo);

        if (! writer.writeSampleData (source))
            return false;

        numSamplesToRead -= numToDo;
        startSample += numToDo;
    }

    return true;
}

bool AudioFormatWriter::writeFromAudioReader (AudioFormatReader& reader,
                                              int64 startSample,
                                              int64 numSamplesToRead)
{
    if (numSamplesToRead < 0)
        numSamplesToRead = reader.lengthInSamples;

    // numChannels is set by the writer subclass, so may hold a value that doesn't fit in an int
    const auto numDestChannels = (int) jmin (numChannels, (unsigned int) std::numeric_limits<int>::max());

    // The samples are read in the reader's native type, so that no precision is lost
    // before they are converted to the format of this writer
    if (! reader.usesFloatingPointData)
        return writeFromAudioReaderImpl<int> (*this, reader, startSample, numSamplesToRead, numDestChannels);

    if (reader.bitsPerSample > 32)
        return writeFromAudioReaderImpl<double> (*this, reader, startSample, numSamplesToRead, numDestChannels);

    return writeFromAudioReaderImpl<float> (*this, reader, startSample, numSamplesToRead, numDestChannels);
}

bool AudioFormatWriter::writeFromAudioSource (AudioSource& source, int numSamplesToRead, const int samplesPerBlock)
{
    AudioBuffer<float> tempBuffer (getNumChannels(), samplesPerBlock);

    while (numSamplesToRead > 0)
    {
        auto numToDo = jmin (numSamplesToRead, samplesPerBlock);

        AudioSourceChannelInfo info (&tempBuffer, 0, numToDo);
        info.clearActiveBufferRegion();

        source.getNextAudioBlock (info);

        if (! writeFromAudioSampleBuffer (tempBuffer, 0, numToDo))
            return false;

        numSamplesToRead -= numToDo;
    }

    return true;
}

bool AudioFormatWriter::writeFromFloatArrays (const float* const* channels, int numSourceChannels, int numSamples)
{
    if (numSamples <= 0)
        return true;

    jassert (numSourceChannels > 0);

    if (numSourceChannels <= 0)
        return false;

    ConstChannelsSlice source (Span<const float* const> (channels, (size_t) numSourceChannels), numSamples);
    return writeSampleData (source);
}

bool AudioFormatWriter::writeFromDoubleArrays (const double* const* channels, int numSourceChannels, int numSamples)
{
    if (numSamples <= 0)
        return true;

    jassert (numSourceChannels > 0);

    if (numSourceChannels <= 0)
        return false;

    ConstChannelsSlice source (Span<const double* const> (channels, (size_t) numSourceChannels), numSamples);
    return writeSampleData (source);
}

template <typename SampleType>
bool AudioFormatWriter::writeFromAudioSampleBufferImpl (const AudioBuffer<SampleType>& buffer, int startSample, int numSamples)
{
    jassert (startSample >= 0 && startSample + numSamples <= buffer.getNumSamples() && buffer.getNumChannels() > 0);

    if (numSamples <= 0)
        return true;

    auto source = ConstChannelsSlice (Span<const SampleType* const> (buffer.getArrayOfReadPointers(), (size_t) buffer.getNumChannels()),
                                      buffer.getNumSamples())
                        .advanced (startSample)
                        .withClampedLengthInFrames (numSamples);
    return writeSampleData (source);
}

bool AudioFormatWriter::writeFromAudioSampleBuffer (const AudioBuffer<float>& source, int startSample, int numSamples)
{
    return writeFromAudioSampleBufferImpl (source, startSample, numSamples);
}

bool AudioFormatWriter::writeFromAudioSampleBuffer (const AudioBuffer<double>& source, int startSample, int numSamples)
{
    return writeFromAudioSampleBufferImpl (source, startSample, numSamples);
}

bool AudioFormatWriter::flush()
{
    return false;
}

//==============================================================================
class AudioFormatWriter::ThreadedWriter::Buffer final : private TimeSliceClient
{
public:
    Buffer (TimeSliceThread& tst, AudioFormatWriter* w, int channels, int numSamples)
        : fifo (numSamples),
          buffer (channels, numSamples),
          timeSliceThread (tst),
          writer (w)
    {
        timeSliceThread.addTimeSliceClient (this);
    }

    ~Buffer() override
    {
        isRunning = false;
        timeSliceThread.removeTimeSliceClient (this);

        while (writePendingData() == 0)
        {}
    }

    bool write (const float* const* data, int numSamples)
    {
        if (numSamples <= 0 || ! isRunning)
            return true;

        jassert (timeSliceThread.isThreadRunning());  // you need to get your thread running before pumping data into this!

        int start1, size1, start2, size2;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        if (size1 + size2 < numSamples)
            return false;

        for (int i = buffer.getNumChannels(); --i >= 0;)
        {
            buffer.copyFrom (i, start1, data[i], size1);
            buffer.copyFrom (i, start2, data[i] + size1, size2);
        }

        fifo.finishedWrite (size1 + size2);
        timeSliceThread.notify();
        return true;
    }

    int useTimeSlice() override
    {
        return writePendingData();
    }

    int writePendingData()
    {
        auto numToDo = fifo.getTotalSize() / 4;

        int start1, size1, start2, size2;
        fifo.prepareToRead (numToDo, start1, size1, start2, size2);

        if (size1 <= 0)
            return 10;

        writer->writeFromAudioSampleBuffer (buffer, start1, size1);

        const ScopedLock sl (thumbnailLock);

        if (receiver != nullptr)
            receiver->addBlock (samplesWritten, buffer, start1, size1);

        samplesWritten += size1;

        if (size2 > 0)
        {
            writer->writeFromAudioSampleBuffer (buffer, start2, size2);

            if (receiver != nullptr)
                receiver->addBlock (samplesWritten, buffer, start2, size2);

            samplesWritten += size2;
        }

        fifo.finishedRead (size1 + size2);

        if (samplesPerFlush > 0)
        {
            flushSampleCounter -= size1 + size2;

            if (flushSampleCounter <= 0)
            {
                flushSampleCounter = samplesPerFlush;
                writer->flush();
            }
        }

        return 0;
    }

    void setDataReceiver (IncomingDataReceiver* newReceiver)
    {
        if (newReceiver != nullptr)
            newReceiver->reset (buffer.getNumChannels(), writer->getSampleRate(), 0);

        const ScopedLock sl (thumbnailLock);
        receiver = newReceiver;
        samplesWritten = 0;
    }

    void setFlushInterval (int numSamples) noexcept
    {
        samplesPerFlush = numSamples;
    }

private:
    AbstractFifo fifo;
    AudioBuffer<float> buffer;
    TimeSliceThread& timeSliceThread;
    std::unique_ptr<AudioFormatWriter> writer;
    CriticalSection thumbnailLock;
    IncomingDataReceiver* receiver = {};
    int64 samplesWritten = 0;
    int samplesPerFlush = 0, flushSampleCounter = 0;
    std::atomic<bool> isRunning { true };

    JUCE_DECLARE_NON_COPYABLE (Buffer)
};

AudioFormatWriter::ThreadedWriter::ThreadedWriter (AudioFormatWriter* writer, TimeSliceThread& backgroundThread, int numSamplesToBuffer)
    : buffer (new AudioFormatWriter::ThreadedWriter::Buffer (backgroundThread, writer, (int) writer->numChannels, numSamplesToBuffer))
{
}

AudioFormatWriter::ThreadedWriter::~ThreadedWriter()
{
}

bool AudioFormatWriter::ThreadedWriter::write (const float* const* data, int numSamples)
{
    return buffer->write (data, numSamples);
}

void AudioFormatWriter::ThreadedWriter::setDataReceiver (AudioFormatWriter::ThreadedWriter::IncomingDataReceiver* receiver)
{
    buffer->setDataReceiver (receiver);
}

void AudioFormatWriter::ThreadedWriter::setFlushInterval (int numSamplesPerFlush) noexcept
{
    buffer->setFlushInterval (numSamplesPerFlush);
}

//==============================================================================
//==============================================================================
#if JUCE_UNIT_TESTS

class AudioFormatWriterTests final : public UnitTest
{
public:
    AudioFormatWriterTests() : UnitTest ("AudioFormatWriter", UnitTestCategories::audio) {}

    void runTest() override
    {
        testCase ("The default writeSampleData() implementation passes floats to floating point writers", [&]
        {
            const std::vector<double> samples { -1.5, -1.0, -0.61234567890123, 0.0, 0.31234567890123, 1.0, 1.5 };
            const double* channels[] { samples.data() };

            LegacyWriter writer (1, true);
            expect (writer.writeFromDoubleArrays (channels, 1, (int) samples.size()));

            const auto written = reinterpretToFloat (writer.channelData[0]);
            expect (written.size() == samples.size());

            if (written.size() != samples.size())
                return;

            for (auto [index, value] : enumerate (written, size_t{}))
                expect (exactlyEqual (value, (float) samples[index]));
        });

        testCase ("The default writeSampleData() implementation passes full-range integers to fixed point writers", [&]
        {
            const auto maximum = std::numeric_limits<int>::max();

            const std::vector<double> samples  { -1.5,     -1.0,     -0.5,                        0.0, 0.25,                        1.0,     1.5 };
            const std::vector<int>    expected { -maximum, -maximum, roundToInt (maximum * -0.5), 0,   roundToInt (maximum * 0.25), maximum, maximum };
            const double* channels[] { samples.data() };

            LegacyWriter writer (1, false);
            expect (writer.writeFromDoubleArrays (channels, 1, (int) samples.size()));
            expect (writer.channelData[0] == expected);
        });

        testCase ("The default writeSampleData() implementation handles blocks larger than its internal buffer", [&]
        {
            constexpr auto numSamples = 10000;
            std::vector<double> left ((size_t) numSamples), right ((size_t) numSamples);

            for (auto [index, value] : enumerate (left, size_t{}))
            {
                value = (double) index / (double) numSamples;
                right[index] = -value;
            }

            const double* channels[] { left.data(), right.data() };

            LegacyWriter writer (2, true);
            expect (writer.writeFromDoubleArrays (channels, 2, numSamples));

            const std::array sources { &left, &right };

            for (const auto [channel, samples] : enumerate (sources, size_t{}))
            {
                const auto written = reinterpretToFloat (writer.channelData[channel]);
                expect (written.size() == samples->size());

                if (written.size() != samples->size())
                    return;

                auto allEqual = true;

                for (auto [index, value] : enumerate (written, size_t{}))
                    allEqual = allEqual && exactlyEqual (value, (float) (*samples)[index]);

                expect (allEqual);
            }
        });

        testCase ("The default write() implementation passes integers from fixed point writers to writeSampleData()", [&]
        {
            const std::vector<int> samples { std::numeric_limits<int>::min(), -0x40000000, 0, 0x40000000, std::numeric_limits<int>::max() };
            const int* channels[] { samples.data(), nullptr };

            Writer writer (1, false);

            JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
            expect (writer.write (channels, (int) samples.size()));
            JUCE_END_IGNORE_DEPRECATION_WARNINGS

            expect (writer.channelData[0] == std::vector<double> { -1.0, -0.5, 0.0, 0.5, 1.0 - 1.0 / 2147483648.0 });
        });

        testCase ("The default write() implementation passes floats from floating point writers to writeSampleData()", [&]
        {
            const std::vector<float> samples { -1.0f, -0.5f, 0.0f, 0.25f, 1.0f };
            const float* channels[] { samples.data(), nullptr };

            Writer writer (1, true);

            JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
            expect (writer.write (reinterpret_cast<const int**> (channels), (int) samples.size()));
            JUCE_END_IGNORE_DEPRECATION_WARNINGS

            expect (writer.channelData[0] == std::vector<double> { -1.0, -0.5, 0.0, 0.25, 1.0 });
        });

        testCase ("Samples beyond the start of an AudioBuffer can be written", [&]
        {
            AudioBuffer<float> buffer (2, 6);

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < 6; ++sample)
                    buffer.setSample (channel, sample, (float) (channel * 8 + sample) / 16.0f);

            Writer writer (2, true);
            expect (writer.writeFromAudioSampleBuffer (buffer, 2, 3));

            expect (writer.channelData[0] == std::vector<double> { 0.125, 0.1875, 0.25 });
            expect (writer.channelData[1] == std::vector<double> { 0.625, 0.6875, 0.75 });
        });
    }

private:
    // A writer that only overrides the deprecated write(), to test the default
    // implementation of writeSampleData()
    struct LegacyWriter final : public AudioFormatWriter
    {
        LegacyWriter (int numChannelsToUse, bool isFloatingPoint)
            : AudioFormatWriter (nullptr, "test", 44100.0, (unsigned int) numChannelsToUse, 32),
              channelData ((size_t) numChannelsToUse)
        {
            usesFloatingPointData = isFloatingPoint;
        }

        JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
        bool write (const int** samplesToWrite, int numSamples) override
        {
            size_t numChannelsInWrite = 0;

            while (samplesToWrite[numChannelsInWrite] != nullptr)
                ++numChannelsInWrite;

            for (size_t ch = 0; ch < jmin (channelData.size(), numChannelsInWrite); ++ch)
                channelData[ch].insert (channelData[ch].end(), samplesToWrite[ch], samplesToWrite[ch] + numSamples);

            return true;
        }
        JUCE_END_IGNORE_DEPRECATION_WARNINGS

        std::vector<std::vector<int>> channelData;
    };

    // A writer that overrides writeSampleData() and stores the samples as doubles, to
    // test the default implementation of the deprecated write()
    struct Writer final : public AudioFormatWriter
    {
        Writer (int numChannelsToUse, bool isFloatingPoint)
            : AudioFormatWriter (nullptr, "test", 44100.0, (unsigned int) numChannelsToUse, 32),
              channelData ((size_t) numChannelsToUse)
        {
            usesFloatingPointData = isFloatingPoint;
        }

        bool writeSampleData (ConstChannelsSlice& source) override
        {
            const auto numSamples = source.getNumFramesRemaining();
            const auto numSamplesToAppend = (size_t) numSamples;
            std::vector<double*> channels (channelData.size());

            for (auto [index, channel] : enumerate (channelData, size_t{}))
            {
                channel.resize (channel.size() + numSamplesToAppend);
                channels[index] = channel.data() + channel.size() - numSamplesToAppend;
            }

            source.readSamplesInto ({ Span<double* const> (channels.data(), channels.size()), numSamples });
            return true;
        }

        std::vector<std::vector<double>> channelData;
    };

    static std::vector<float> reinterpretToFloat (const std::vector<int>& ints)
    {
        std::vector<float> result (ints.size());
        memcpy (result.data(), ints.data(), ints.size() * sizeof (int));
        return result;
    }
};

static AudioFormatWriterTests audioFormatWriterTests;

#endif

} // namespace juce
