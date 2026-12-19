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

static bool requiresDoublePrecision (const AudioFormatReader& reader)
{
    return reader.bitsPerSample > 32 || (reader.bitsPerSample > 24 && ! reader.usesFloatingPointData);
}

BufferingAudioReader::BufferingAudioReader (AudioFormatReader* sourceReader,
                                            TimeSliceThread& timeSliceThread,
                                            int samplesToBuffer)
    : AudioFormatReader (nullptr, sourceReader->getFormatName()),
      source (sourceReader), thread (timeSliceThread),
      numBlocks (1 + (samplesToBuffer / samplesPerBlock))
{
    sampleRate            = source->sampleRate;
    lengthInSamples       = source->lengthInSamples;
    numChannels           = source->numChannels;
    metadataValues        = source->metadataValues;
    bitsPerSample         = requiresDoublePrecision (*source) ? 64 : 32;
    usesFloatingPointData = true;

    floatChannelPointers.resize (numChannels);
    doubleChannelPointers.resize (numChannels);

    timeSliceThread.addTimeSliceClient (this);
}

BufferingAudioReader::~BufferingAudioReader()
{
    thread.removeTimeSliceClient (this);
}

void BufferingAudioReader::setReadTimeout (int timeoutMilliseconds) noexcept
{
    timeoutMs = timeoutMilliseconds;
}

template <typename SampleType>
static void writeBufferedSamples (ChannelsSlice& dest,
                                  const AudioBuffer<SampleType>& buffer,
                                  std::vector<const SampleType*>& channels,
                                  int offset,
                                  int numSamples)
{
    jassert ((int) channels.size() == buffer.getNumChannels());

    for (auto [index, channel] : enumerate (channels, int{}))
        channel = buffer.getReadPointer (index, offset);

    dest.writeSamplesFrom ({ Span<const SampleType* const> (channels.data(), channels.size()), numSamples });
}

bool BufferingAudioReader::readSampleData (ChannelsSlice& destChannels, int64 startSampleInFile)
{
    auto startTime = Time::getMillisecondCounter();

    const ScopedLock sl (lock);
    nextReadPosition = startSampleInFile;

    bool allSamplesRead = true;

    while (destChannels.getNumFramesRemaining() > 0)
    {
        if (auto block = getBlockContaining (startSampleInFile))
        {
            auto offset = (int) (startSampleInFile - block->range.getStart());
            auto numToDo = (int) jmin (destChannels.getNumFramesRemaining(), block->range.getEnd() - startSampleInFile);

            if (requiresDoublePrecision (*source))
                writeBufferedSamples (destChannels, block->doubleBuffer, doubleChannelPointers, offset, numToDo);
            else
                writeBufferedSamples (destChannels, block->buffer, floatChannelPointers, offset, numToDo);

            startSampleInFile += numToDo;

            allSamplesRead = allSamplesRead && block->allSamplesRead;
        }
        else
        {
            if (timeoutMs >= 0 && Time::getMillisecondCounter() >= startTime + (uint32) timeoutMs)
            {
                destChannels.writeSilence (destChannels.getNumFramesRemaining());
                allSamplesRead = false;
                break;
            }
            else
            {
                ScopedUnlock ul (lock);
                Thread::yield();
            }
        }
    }

    return allSamplesRead;
}

BufferingAudioReader::BufferedBlock::BufferedBlock (AudioFormatReader& reader, int64 pos, int numSamples)
    : range (pos, pos + numSamples)
{
    if (requiresDoublePrecision (reader))
    {
        doubleBuffer = { (int) reader.numChannels, numSamples };
        allSamplesRead = reader.read (&doubleBuffer, 0, numSamples, pos, true, true);
    }
    else
    {
        buffer = { (int) reader.numChannels, numSamples };
        allSamplesRead = reader.read (&buffer, 0, numSamples, pos, true, true);
    }
}

BufferingAudioReader::BufferedBlock* BufferingAudioReader::getBlockContaining (int64 pos) const noexcept
{
    for (auto* b : blocks)
        if (b->range.contains (pos))
            return b;

    return nullptr;
}

int BufferingAudioReader::useTimeSlice()
{
    return readNextBufferChunk() ? 1 : 100;
}

bool BufferingAudioReader::readNextBufferChunk()
{
    auto pos = (nextReadPosition.load() / samplesPerBlock) * samplesPerBlock;
    auto endPos = jmin (lengthInSamples, pos + numBlocks * samplesPerBlock);

    OwnedArray<BufferedBlock> newBlocks;

    for (int i = blocks.size(); --i >= 0;)
        if (blocks.getUnchecked (i)->range.intersects (Range<int64> (pos, endPos)))
            newBlocks.add (blocks.getUnchecked (i));

    if (newBlocks.size() == numBlocks)
    {
        newBlocks.clear (false);
        return false;
    }

    for (auto p = pos; p < endPos; p += samplesPerBlock)
    {
        if (getBlockContaining (p) == nullptr)
        {
            newBlocks.add (new BufferedBlock (*source, p, samplesPerBlock));
            break; // just do one block
        }
    }

    {
        const ScopedLock sl (lock);
        newBlocks.swapWith (blocks);
    }

    for (int i = blocks.size(); --i >= 0;)
        newBlocks.removeObject (blocks.getUnchecked (i), false);

    return true;
}


//==============================================================================
//==============================================================================
#if JUCE_UNIT_TESTS

static bool isSilent (const AudioBuffer<float>& b)
{
    for (int channel = 0; channel < b.getNumChannels(); ++channel)
        if (b.findMinMax (channel, 0, b.getNumSamples()) != Range<float>{})
            return false;

    return true;
}

template <typename SampleType>
struct TestAudioFormatReader : public AudioFormatReader
{
    explicit TestAudioFormatReader (const AudioBuffer<SampleType>* b)
        : AudioFormatReader (nullptr, {}),
          buffer (b)
    {
        jassert (buffer != nullptr);
        sampleRate            = 44100.0f;
        bitsPerSample         = std::is_same_v<SampleType, float> ? 32 : 64;
        usesFloatingPointData = true;
        lengthInSamples       = buffer->getNumSamples();
        numChannels           = (unsigned int) buffer->getNumChannels();
    }

    bool readSampleData (ChannelsSlice& dest, int64 startSampleInFile) override
    {
        std::vector<const SampleType*> channels;

        for (int i = 0; i < buffer->getNumChannels(); ++i)
            channels.push_back (buffer->getReadPointer (i, (int) startSampleInFile));

        dest.writeSamplesFrom ({ Span<const SampleType* const> (channels.data(), channels.size()), dest.getNumFramesRemaining() });
        return true;
    }

    const AudioBuffer<SampleType>* buffer;
};

static AudioBuffer<float> generateTestBuffer (Random& random, int bufferSize)
{
    AudioBuffer<float> buffer { 2, bufferSize };

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            buffer.setSample (channel, sample, random.nextFloat());

    return buffer;
}

class BufferingAudioReaderTests final : public UnitTest
{
public:
    BufferingAudioReaderTests()  : UnitTest ("BufferingAudioReader", UnitTestCategories::audio)  {}

    void runTest() override
    {
        constexpr int maximumTimeoutMs { 30'000 };

        TimeSliceThread thread ("TestBackgroundThread");
        thread.startThread (Thread::Priority::normal);

        beginTest ("Reading samples from a blocked reader should produce silence");
        {
            struct BlockingReader final : public TestAudioFormatReader<float>
            {
                explicit BlockingReader (const AudioBuffer<float>* b)
                    : TestAudioFormatReader (b)
                {
                }

                bool readSampleData (ChannelsSlice& dest, int64 startSampleInFile) override
                {
                    unblock.wait();
                    return TestAudioFormatReader::readSampleData (dest, startSampleInFile);
                }

                WaitableEvent unblock;
            };

            Random random { getRandom() };
            constexpr auto bufferSize = 1024;

            const auto source = generateTestBuffer (random, bufferSize);
            expect (! isSilent (source));

            auto* blockingReader = new BlockingReader (&source);
            BufferingAudioReader reader (blockingReader, thread, bufferSize);

            auto destination = generateTestBuffer (random, bufferSize);
            expect (! isSilent (destination));

            read (reader, destination);
            expect (isSilent (destination));

            blockingReader->unblock.signal();
        }

        beginTest ("Reading samples from a reader should produce the same samples as its source");
        {
            Random random { getRandom() };

            for (auto i = 4; i < 18; ++i)
            {
                const auto bufferSize = 1 << i;
                const auto source = generateTestBuffer (random, bufferSize);
                expect (! isSilent (source));

                BufferingAudioReader reader (new TestAudioFormatReader (&source), thread, bufferSize);
                reader.setReadTimeout (maximumTimeoutMs);

                auto destination = generateTestBuffer (random, bufferSize);
                expect (! isSilent (destination));
                expect (source != destination);

                read (reader, destination);
                expect (source == destination);
            }
        }

        beginTest ("Reading double-precision samples should produce the same samples as its source");
        {
            const auto bufferSize = 1 << 6;
            std::vector<double> sourceData { -1.0, -0.87654321098765, -0.321098765432, 0.0, 0.12345678901234, 0.5, 1.0 };
            auto* sourcePtr = sourceData.data();
            AudioBuffer<double> source { &sourcePtr, 1, (int) sourceData.size() };

            BufferingAudioReader reader (new TestAudioFormatReader (&source), thread, bufferSize);
            reader.setReadTimeout (maximumTimeoutMs);

            AudioBuffer<double> destination (1, (int) sourceData.size());
            destination.clear();
            expect (source != destination);

            read (reader, destination);
            expect (source == destination);
        }

        beginTest ("Reading double-precision samples from a 32-bit integer source should produce the same samples as its source");
        {
            const auto bufferSize = 1 << 6;
            const std::vector<double> sourceData { -1.0, -0.87654321098765, -0.321098765432, 0.0, 0.12345678901234, 0.5, 1.0 };
            const auto numSamples = (int) sourceData.size();

            MemoryBlock block;
            WavAudioFormat format;

            {
                std::unique_ptr<OutputStream> stream = std::make_unique<MemoryOutputStream> (block, false);
                auto writer = format.createWriterFor (stream,
                                                      AudioFormatWriterOptions{}.withSampleRate (48000.0)
                                                                                .withNumChannels (1)
                                                                                .withBitsPerSample (32)
                                                                                .withSampleFormat (AudioFormatWriterOptions::SampleFormat::integral));
                expect (writer != nullptr);

                if (writer == nullptr)
                    return;

                const auto* sourcePtr = sourceData.data();
                expect (writer->writeFromDoubleArrays (&sourcePtr, 1, numSamples));
            }

            const auto createSourceReader = [&]
            {
                return format.createReaderFor (new MemoryInputStream (block, false), true);
            };

            AudioBuffer<double> source (1, numSamples);

            {
                auto sourceReader = rawToUniquePtr (createSourceReader());
                expect (sourceReader != nullptr);

                if (sourceReader == nullptr)
                    return;

                expect (! sourceReader->usesFloatingPointData);
                expect (sourceReader->read (&source, 0, numSamples, 0, true, true));
            }

            // The test is only meaningful if the samples can't be represented by single-precision floats
            expect (! exactlyEqual ((double) (float) source.getSample (0, 1), source.getSample (0, 1)));

            BufferingAudioReader reader (createSourceReader(), thread, bufferSize);
            reader.setReadTimeout (maximumTimeoutMs);

            AudioBuffer<double> destination (1, numSamples);
            destination.clear();

            read (reader, destination);
            expect (source == destination);
        }

        beginTest ("Reading double-precision samples from nested readers should produce the same samples as the source");
        {
            const auto bufferSize = 1 << 6;
            std::vector<double> sourceData { -1.0, -0.87654321098765, -0.321098765432, 0.0, 0.12345678901234, 0.5, 1.0 };
            auto* sourcePtr = sourceData.data();
            AudioBuffer<double> source { &sourcePtr, 1, (int) sourceData.size() };

            TimeSliceThread innerThread ("TestInnerBackgroundThread");
            innerThread.startThread (Thread::Priority::normal);

            auto* innerReader = new BufferingAudioReader (new TestAudioFormatReader (&source), innerThread, bufferSize);
            innerReader->setReadTimeout (maximumTimeoutMs);

            BufferingAudioReader reader (innerReader, thread, bufferSize);
            reader.setReadTimeout (maximumTimeoutMs);

            AudioBuffer<double> destination (1, (int) sourceData.size());
            destination.clear();
            expect (source != destination);

            read (reader, destination);
            expect (source == destination);
        }
    }

private:
    template <typename SampleType>
    void read (BufferingAudioReader& reader, AudioBuffer<SampleType>& readBuffer)
    {
        constexpr int blockSize = 1024;

        const auto numSamples = readBuffer.getNumSamples();
        int readPos = 0;

        for (;;)
        {
            reader.read (&readBuffer, readPos, jmin (blockSize, numSamples - readPos), readPos, true, true);

            readPos += blockSize;

            if (readPos >= numSamples)
                break;
        }
    }
};

static BufferingAudioReaderTests bufferingAudioReaderTests;

#endif

} // namespace juce
