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

AudioFormatReader::AudioFormatReader (InputStream* in, const String& name)
    : input (in), formatName (name)
{
}

AudioFormatReader::~AudioFormatReader()
{
    delete input;
}

bool AudioFormatReader::read (float* const* destChannels, int numDestChannels,
                              int64 startSampleInSource, int numSamplesToRead)
{
    return readImpl (destChannels, numDestChannels, startSampleInSource, numSamplesToRead, false);
}

bool AudioFormatReader::read (int* const* destChannels,
                              int numDestChannels,
                              int64 startSampleInSource,
                              int numSamplesToRead,
                              bool fillLeftoverChannelsWithCopies)
{
    if (usesFloatingPointData)
    {
        return readImpl (reinterpret_cast<float* const*> (destChannels),
                         numDestChannels,
                         startSampleInSource,
                         numSamplesToRead,
                         fillLeftoverChannelsWithCopies);
    }

    return readImpl (destChannels, numDestChannels, startSampleInSource, numSamplesToRead, fillLeftoverChannelsWithCopies);
}

bool AudioFormatReader::read (double* const* destChannels,
                              int numDestChannels,
                              int64 startSampleInSource,
                              int numSamplesToRead,
                              bool fillLeftoverChannelsWithCopies)
{
    // Issuing a read for zero channels is a well-defined (no) operation.
    jassert (numDestChannels >= 0);

    return readImpl (destChannels, numDestChannels, startSampleInSource, numSamplesToRead, fillLeftoverChannelsWithCopies);
}

template <typename SampleType>
bool AudioFormatReader::readImpl (SampleType* const* destChannels,
                                  int numDestChannels,
                                  int64 startSampleInSource,
                                  int numSamplesToRead,
                                  bool fillLeftoverChannelsWithCopies)
{
    if (numDestChannels <= 0 || numSamplesToRead <= 0)
        return true;

    // numChannels is set by the reader subclass, so may hold a value that doesn't fit in an int
    const auto numSourceChannels = (int) jmin (numChannels, (unsigned int) std::numeric_limits<int>::max());
    const auto numChannelsToRead = jmin (numSourceChannels, numDestChannels);
    ChannelsSlice converter (Span<SampleType* const> (destChannels, (size_t) numChannelsToRead), numSamplesToRead);

    if (startSampleInSource < 0)
    {
        converter.writeSilence (jmin (-startSampleInSource, (int64) numSamplesToRead));
        startSampleInSource = 0;
    }

    const auto numSamplesAvailable = jlimit ((int64) 0, converter.getNumFramesRemaining(), lengthInSamples - startSampleInSource);

    if (numSamplesAvailable > 0 && numChannelsToRead > 0)
    {
        auto availableSamples = ChannelsSlice { converter }.withClampedLengthInFrames (numSamplesAvailable);

        if (! readSampleData (availableSamples, startSampleInSource))
            return false;

        converter.skip (numSamplesAvailable - availableSamples.getNumFramesRemaining());
    }

    converter.writeSilence (converter.getNumFramesRemaining());

    if (numSourceChannels < numDestChannels)
    {
        // Computed as a separate step because GCC 7 reports a spurious sign-conversion
        // warning for sizeof (SampleType) * (size_t) numSamplesToRead in a template
        const auto numBytesPerChannel = (size_t) numSamplesToRead * sizeof (SampleType);

        if (fillLeftoverChannelsWithCopies)
        {
            auto lastFullChannel = destChannels[0];

            for (int i = numSourceChannels; --i > 0;)
            {
                if (destChannels[i] != nullptr)
                {
                    lastFullChannel = destChannels[i];
                    break;
                }
            }

            if (lastFullChannel != nullptr)
                for (int i = numSourceChannels; i < numDestChannels; ++i)
                    if (auto d = destChannels[i])
                        memcpy (d, lastFullChannel, numBytesPerChannel);
        }
        else
        {
            for (int i = numSourceChannels; i < numDestChannels; ++i)
                if (auto d = destChannels[i])
                    zeromem (d, numBytesPerChannel);
        }
    }

    return true;
}

bool AudioFormatReader::read (AudioBuffer<float>* buffer,
                              int startSample,
                              int numSamples,
                              int64 readerStartSample,
                              bool useReaderLeftChan,
                              bool useReaderRightChan)
{
    return readIntoBuffer (buffer, startSample, numSamples, readerStartSample, useReaderLeftChan, useReaderRightChan);
}

bool AudioFormatReader::read (AudioBuffer<double>* buffer,
                              int startSample,
                              int numSamples,
                              int64 readerStartSample,
                              bool useReaderLeftChan,
                              bool useReaderRightChan)
{
    return readIntoBuffer (buffer, startSample, numSamples, readerStartSample, useReaderLeftChan, useReaderRightChan);
}

template <typename SampleType>
bool AudioFormatReader::readIntoBuffer (AudioBuffer<SampleType>* buffer,
                                        int startSample,
                                        int numSamples,
                                        int64 readerStartSample,
                                        bool useReaderLeftChan,
                                        bool useReaderRightChan)
{
    jassert (buffer != nullptr);
    jassert (startSample >= 0 && startSample + numSamples <= buffer->getNumSamples());

    if (numSamples <= 0)
        return true;

    auto numTargetChannels = buffer->getNumChannels();

    if (numTargetChannels <= 2)
    {
        SampleType* dests[2] = { buffer->getWritePointer (0, startSample),
                                 numTargetChannels > 1 ? buffer->getWritePointer (1, startSample) : nullptr };
        SampleType* chans[3] = {};

        if (useReaderLeftChan == useReaderRightChan)
        {
            chans[0] = dests[0];

            if (numChannels > 1)
                chans[1] = dests[1];
        }
        else if (useReaderLeftChan || (numChannels == 1))
        {
            chans[0] = dests[0];
        }
        else if (useReaderRightChan)
        {
            chans[1] = dests[0];
        }

        if (! readImpl (chans, 2, readerStartSample, numSamples, true))
            return false;

        // if the target's stereo and the source is mono, dupe the first channel
        if (numTargetChannels > 1
            && (chans[0] == nullptr || chans[1] == nullptr)
            && (dests[0] != nullptr && dests[1] != nullptr))
        {
            memcpy (dests[1], dests[0], (size_t) numSamples * sizeof (SampleType));
        }

        return true;
    }

    const auto readChannels = [&] (SampleType** chans)
    {
        for (int j = 0; j < numTargetChannels; ++j)
            chans[j] = buffer->getWritePointer (j, startSample);

        return readImpl (chans, numTargetChannels, readerStartSample, numSamples, true);
    };

    if (numTargetChannels <= 64)
    {
        SampleType* chans[64];
        return readChannels (chans);
    }

    HeapBlock<SampleType*> chans (numTargetChannels);
    return readChannels (chans.get());
}

bool AudioFormatReader::readSampleData (ChannelsSlice& destChannels, int64 startSampleInFile)
{
    // Subclasses must override either readSampleData() or the deprecated readSamples()
    if (isInsideDefaultReadSampleData)
    {
        jassertfalse;
        return false;
    }

    const ScopedValueSetter<bool> scope (isInsideDefaultReadSampleData, true);

    constexpr int bufferSize = 4096;
    const auto numDestChannels = (int) destChannels.getNumChannels();
    const auto numChannelsToRead = (size_t) numDestChannels;

    legacyReadBuffer.resize ((size_t) bufferSize * numChannelsToRead);
    legacyReadChannels.resize (numChannelsToRead);

    for (auto [index, channel] : enumerate (legacyReadChannels, size_t{}))
        channel = legacyReadBuffer.data() + bufferSize * index;

    while (destChannels.getNumFramesRemaining() > 0)
    {
        const auto numThisTime = (int) jmin (destChannels.getNumFramesRemaining(), (int64) bufferSize);

        JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
        const auto ok = readSamples (legacyReadChannels.data(), numDestChannels, 0, startSampleInFile, numThisTime);
        JUCE_END_IGNORE_DEPRECATION_WARNINGS

        if (! ok)
            return false;

        if (usesFloatingPointData)
        {
            destChannels.writeSamplesFrom ({ Span<const float* const> (reinterpret_cast<const float* const*> (legacyReadChannels.data()),
                                                                       (size_t) numDestChannels),
                                             numThisTime });
        }
        else
        {
            destChannels.writeSamplesFrom ({ Span<const int* const> (legacyReadChannels.data(), (size_t) numDestChannels), numThisTime });
        }

        startSampleInFile += numThisTime;
    }

    return true;
}

bool AudioFormatReader::readSamples (int* const* destChannels,
                                     int numDestChannels,
                                     int startOffsetInDestBuffer,
                                     int64 startSampleInFile,
                                     int numSamples)
{
    clearSamplesBeyondAvailableLength (destChannels, numDestChannels, startOffsetInDestBuffer,
                                       startSampleInFile, numSamples, lengthInSamples);

    if (numSamples <= 0 || numDestChannels <= 0)
        return true;

    const auto readInto = [&] (auto converter)
    {
        const auto ok = readSampleData (converter, startSampleInFile);
        converter.writeSilence (converter.getNumFramesRemaining());
        return ok;
    };

    if (usesFloatingPointData)
    {
        return readInto (ChannelsSlice { Span<float* const> (reinterpret_cast<float* const*> (destChannels), (size_t) numDestChannels), startOffsetInDestBuffer + numSamples }.advanced (startOffsetInDestBuffer));
    }

    return readInto (ChannelsSlice { Span<int* const> (destChannels, (size_t) numDestChannels), startOffsetInDestBuffer + numSamples }.advanced (startOffsetInDestBuffer));
}

void AudioFormatReader::readMaxLevels (int64 startSampleInFile, int64 numSamples,
                                       Range<float>* const results, const int channelsToRead)
{
    jassert (channelsToRead > 0 && channelsToRead <= (int) numChannels);

    if (numSamples <= 0)
    {
        for (int i = 0; i < channelsToRead; ++i)
            results[i] = Range<float>();

        return;
    }

    auto bufferSize = (int) jmin (numSamples, (int64) 4096);
    AudioBuffer<float> tempSampleBuffer ((int) channelsToRead, bufferSize);

    auto floatBuffer = tempSampleBuffer.getArrayOfWritePointers();
    auto intBuffer = reinterpret_cast<int* const*> (floatBuffer);
    bool isFirstBlock = true;

    while (numSamples > 0)
    {
        auto numToDo = (int) jmin (numSamples, (int64) bufferSize);

        if (! read (intBuffer, channelsToRead, startSampleInFile, numToDo, false))
            break;

        for (int i = 0; i < channelsToRead; ++i)
        {
            Range<float> r;

            if (usesFloatingPointData)
            {
                r = FloatVectorOperations::findMinAndMax (floatBuffer[i], numToDo);
            }
            else
            {
                auto intRange = Range<int>::findMinAndMax (intBuffer[i], numToDo);

                r = Range<float> ((float) intRange.getStart() / (float) std::numeric_limits<int>::max(),
                                  (float) intRange.getEnd()   / (float) std::numeric_limits<int>::max());
            }

            results[i] = isFirstBlock ? r : results[i].getUnionWith (r);
        }

        isFirstBlock = false;
        numSamples -= numToDo;
        startSampleInFile += numToDo;
    }
}

void AudioFormatReader::readMaxLevels (int64 startSampleInFile, int64 numSamples,
                                       float& lowestLeft, float& highestLeft,
                                       float& lowestRight, float& highestRight)
{
    Range<float> levels[2];

    if (numChannels < 2)
    {
        readMaxLevels (startSampleInFile, numSamples, levels, (int) numChannels);
        levels[1] = levels[0];
    }
    else
    {
        readMaxLevels (startSampleInFile, numSamples, levels, 2);
    }

    lowestLeft   = levels[0].getStart();
    highestLeft  = levels[0].getEnd();
    lowestRight  = levels[1].getStart();
    highestRight = levels[1].getEnd();
}

int64 AudioFormatReader::searchForLevel (int64 startSample,
                                         int64 numSamplesToSearch,
                                         double magnitudeRangeMinimum,
                                         double magnitudeRangeMaximum,
                                         int minimumConsecutiveSamples)
{
    if (numSamplesToSearch == 0)
        return -1;

    const int bufferSize = 4096;
    const size_t channels = numChannels;
    HeapBlock<int> tempSpace (bufferSize * channels + 64);
    std::vector<int*> channelPointers (channels);

    for (auto [index, ptr] : enumerate (channelPointers, size_t{}))
        ptr = tempSpace + (bufferSize * index);

    int consecutive = 0;
    int64 firstMatchPos = -1;

    jassert (magnitudeRangeMaximum > magnitudeRangeMinimum);

    auto doubleMin = jlimit (0.0, (double) std::numeric_limits<int>::max(), magnitudeRangeMinimum * std::numeric_limits<int>::max());
    auto doubleMax = jlimit (doubleMin, (double) std::numeric_limits<int>::max(), magnitudeRangeMaximum * std::numeric_limits<int>::max());
    auto intMagnitudeRangeMinimum = roundToInt (doubleMin);
    auto intMagnitudeRangeMaximum = roundToInt (doubleMax);

    while (numSamplesToSearch != 0)
    {
        auto numThisTime = (int) jmin (std::abs (numSamplesToSearch), (int64) bufferSize);
        int64 bufferStart = startSample;

        if (numSamplesToSearch < 0)
            bufferStart -= numThisTime;

        if (bufferStart >= lengthInSamples)
            break;

        read (channelPointers.data(), (int) channels, bufferStart, numThisTime, false);
        auto num = numThisTime;

        while (--num >= 0)
        {
            if (numSamplesToSearch < 0)
                --startSample;

            auto index = (int) (startSample - bufferStart);

            const auto matches = std::invoke ([&]
            {
                if (usesFloatingPointData)
                {
                    return std::any_of (channelPointers.begin(), channelPointers.end(), [&] (const auto& ptr)
                    {
                        const float sample = std::abs (((float*) ptr) [index]);
                        return magnitudeRangeMinimum <= sample && sample <= magnitudeRangeMaximum;
                    });
                }

                return std::any_of (channelPointers.begin(), channelPointers.end(), [&] (const auto& ptr)
                {
                    const int sample = std::abs (ptr[index]);
                    return intMagnitudeRangeMinimum <= sample && sample <= intMagnitudeRangeMaximum;
                });
            });

            if (matches)
            {
                if (firstMatchPos < 0)
                    firstMatchPos = startSample;

                if (++consecutive >= minimumConsecutiveSamples)
                {
                    if (firstMatchPos < 0 || firstMatchPos >= lengthInSamples)
                        return -1;

                    return firstMatchPos;
                }
            }
            else
            {
                consecutive = 0;
                firstMatchPos = -1;
            }

            if (numSamplesToSearch > 0)
                ++startSample;
        }

        if (numSamplesToSearch > 0)
            numSamplesToSearch -= numThisTime;
        else
            numSamplesToSearch += numThisTime;
    }

    return -1;
}

AudioChannelSet AudioFormatReader::getChannelLayout()
{
    return AudioChannelSet::canonicalChannelSet (static_cast<int> (numChannels));
}

//==============================================================================
MemoryMappedAudioFormatReader::MemoryMappedAudioFormatReader (const File& f, const AudioFormatReader& reader,
                                                              int64 start, int64 length, int frameSize)
    : AudioFormatReader (nullptr, reader.getFormatName()), file (f),
      dataChunkStart (start), dataLength (length), bytesPerFrame (frameSize)
{
    sampleRate      = reader.sampleRate;
    bitsPerSample   = reader.bitsPerSample;
    lengthInSamples = reader.lengthInSamples;
    numChannels     = reader.numChannels;
    metadataValues  = reader.metadataValues;
    usesFloatingPointData = reader.usesFloatingPointData;
}

bool MemoryMappedAudioFormatReader::mapEntireFile()
{
    return mapSectionOfFile (Range<int64> (0, lengthInSamples));
}

bool MemoryMappedAudioFormatReader::mapSectionOfFile (Range<int64> samplesToMap)
{
    if (map == nullptr || samplesToMap != mappedSection)
    {
        map.reset();

        const Range<int64> fileRange (sampleToFilePos (samplesToMap.getStart()),
                                      sampleToFilePos (samplesToMap.getEnd()));

        map.reset (new MemoryMappedFile (file, fileRange, MemoryMappedFile::readOnly));

        if (map->getData() == nullptr)
            map.reset();
        else
            mappedSection = Range<int64> (jmax ((int64) 0, filePosToSample (map->getRange().getStart() + (bytesPerFrame - 1))),
                                          jmin (lengthInSamples, filePosToSample (map->getRange().getEnd())));
    }

    return map != nullptr;
}

static int memoryReadDummyVariable; // used to force the compiler not to optimise-away the read operation

void MemoryMappedAudioFormatReader::touchSample (int64 sample) const noexcept
{
    if (map != nullptr && mappedSection.contains (sample))
        memoryReadDummyVariable += *(char*) sampleToPointer (sample);
    else
        jassertfalse; // you must make sure that the window contains all the samples you're going to attempt to read
}

//==============================================================================
#if JUCE_UNIT_TESTS

class AudioFormatReaderTests final : public UnitTest
{
public:
    AudioFormatReaderTests() : UnitTest ("AudioFormatReader", UnitTestCategories::audio) {}

    void runTest() override
    {
        const auto toDouble = [] (int value) { return (double) value / (1.0 + (double) 0x7fffffff); };
        const auto toFloat  = [&] (int value) { return (float) toDouble (value); };

        testCase ("Fixed point data is converted to doubles with full precision", [&]
        {
            const std::vector<int> samples { std::numeric_limits<int>::min(), -1234567, -1, 0, 1, 1234567, std::numeric_limits<int>::max() };
            TestReader reader ({ samples }, false);

            std::vector<double> dest (samples.size());
            double* dests[] = { dest.data() };
            expect (reader.read (dests, 1, 0, (int) samples.size(), false));

            for (auto [index, value] : enumerate (samples, size_t{}))
                expect (exactlyEqual (dest[index], toDouble (value)));
        });

        testCase ("Floating point data is converted to doubles exactly", [&]
        {
            const std::vector<float> samples { -1.0f, -0.1f, 0.0f, 0.1f, 0.7f, 1.0f, 2.5f };
            TestReader reader ({ reinterpretToInt (samples) }, true);

            std::vector<double> dest (samples.size());
            double* dests[] = { dest.data() };
            expect (reader.read (dests, 1, 0, (int) samples.size(), false));

            for (auto [index, value] : enumerate (samples, size_t{}))
                expect (exactlyEqual (dest[index], (double) value));
        });

        testCase ("Fixed point data is normalised when read through the float interface", [&]
        {
            const std::vector<int> samples { std::numeric_limits<int>::min(), -1234567, -1, 0, 1, 1234567, std::numeric_limits<int>::max() };
            TestReader reader ({ samples }, false);

            std::vector<float> dest (samples.size());
            float* dests[] = { dest.data() };
            expect (reader.read (dests, 1, 0, (int) samples.size()));

            for (auto [index, value] : enumerate (samples, size_t{}))
                expect (exactlyEqual (dest[index], toFloat (value)));

            // The int interface returns the fixed point data unchanged
            std::vector<int> intDest (samples.size());
            int* intDests[] = { intDest.data() };
            expect (reader.read (intDests, 1, 0, (int) samples.size(), false));
            expect (intDest == samples);
        });

        testCase ("Floating point data read through the int interface contains float values", [&]
        {
            const std::vector<float> samples { -1.0f, -0.1f, 0.0f, 0.1f, 0.7f, 1.0f, 2.5f };
            TestReader reader ({ reinterpretToInt (samples) }, true);

            std::vector<int> dest (samples.size());
            int* dests[] = { dest.data() };
            expect (reader.read (dests, 1, 0, (int) samples.size(), false));
            expect (dest == reinterpretToInt (samples));
        });

        testCase ("Reading doubles pads out-of-range regions with zeros and skips null channels", [&]
        {
            const std::vector<int> left  { 1000, 2000, 3000, 4000 };
            const std::vector<int> right { 5000, 6000, 7000, 8000 };
            TestReader reader ({ left, right }, false);

            std::vector<double> dest (8, 1.0);
            double* dests[] = { nullptr, dest.data() };
            expect (reader.read (dests, 2, -2, 8, false));

            // two samples of silence, the four samples of the right channel, then two more of silence
            for (int i = 0; i < 8; ++i)
            {
                const auto expected = (2 <= i && i < 6) ? toDouble (right[(size_t) (i - 2)]) : 0.0;
                expect (exactlyEqual (dest[(size_t) i], expected));
            }
        });

        testCase ("Reading doubles into an AudioBuffer copes with channel mismatches", [&]
        {
            const std::vector<int> left  { 1000, 2000, 3000 };
            const std::vector<int> right { 5000, 6000, 7000 };
            const std::vector<int> third { 9000, 10000, 11000 };

            {
                // a mono source read into a stereo buffer is duplicated
                TestReader mono ({ left }, false);
                AudioBuffer<double> buffer (2, 3);
                expect (mono.read (&buffer, 0, 3, 0, true, true));

                for (int i = 0; i < 3; ++i)
                {
                    expect (exactlyEqual (buffer.getSample (0, i), toDouble (left[(size_t) i])));
                    expect (exactlyEqual (buffer.getSample (1, i), toDouble (left[(size_t) i])));
                }
            }

            {
                // only the right channel of a stereo source is read into a mono buffer
                TestReader stereo ({ left, right }, false);
                AudioBuffer<double> buffer (1, 3);
                expect (stereo.read (&buffer, 0, 3, 0, false, true));

                for (int i = 0; i < 3; ++i)
                    expect (exactlyEqual (buffer.getSample (0, i), toDouble (right[(size_t) i])));
            }

            {
                // more than two channels are read through the multi-channel path
                TestReader multi ({ left, right, third }, false);
                AudioBuffer<double> buffer (3, 5);
                buffer.clear();
                expect (multi.read (&buffer, 1, 3, 0, true, true));

                for (int i = 0; i < 3; ++i)
                {
                    expect (exactlyEqual (buffer.getSample (0, i + 1), toDouble (left[(size_t) i])));
                    expect (exactlyEqual (buffer.getSample (1, i + 1), toDouble (right[(size_t) i])));
                    expect (exactlyEqual (buffer.getSample (2, i + 1), toDouble (third[(size_t) i])));
                }

                expect (exactlyEqual (buffer.getSample (0, 0), 0.0));
                expect (exactlyEqual (buffer.getSample (0, 4), 0.0));
            }
        });

        testCase ("AudioSubsectionReader forwards double-precision reads", [&]
        {
            const std::vector<int> samples { 100, 200, 300, 400, 500, 600 };
            AudioSubsectionReader subsection (new TestReader ({ samples }, false), 2, 3, true);

            std::vector<double> dest (5, 1.0);
            double* dests[] = { dest.data() };
            expect (subsection.read (dests, 1, 0, 5, false));

            for (int i = 0; i < 5; ++i)
            {
                const auto expected = i < 3 ? toDouble (samples[(size_t) (i + 2)]) : 0.0;
                expect (exactlyEqual (dest[(size_t) i], expected));
            }
        });

        testCase ("Readers that only override the deprecated readSamples() can be read through read()", [&]
        {
            const std::vector<int> left  { 1000, 2000, 3000, 4000 };
            const std::vector<int> right { 5000, 6000, 7000, 8000 };
            LegacyReader reader ({ left, right });

            AudioBuffer<float> floatBuffer (2, 6);
            expect (reader.read (&floatBuffer, 0, 6, -1, true, true));

            for (int i = 0; i < 6; ++i)
            {
                const auto inRange = 1 <= i && i < 5;
                expect (exactlyEqual (floatBuffer.getSample (0, i), inRange ? toFloat (left [(size_t) (i - 1)]) : 0.0f));
                expect (exactlyEqual (floatBuffer.getSample (1, i), inRange ? toFloat (right[(size_t) (i - 1)]) : 0.0f));
            }

            std::vector<double> dest (3);
            double* dests[] = { nullptr, dest.data() };
            expect (reader.read (dests, 2, 1, 3, false));

            for (int i = 0; i < 3; ++i)
                expect (exactlyEqual (dest[(size_t) i], toDouble (right[(size_t) (i + 1)])));
        });

        testCase ("The deprecated readSamples() can be called on readers that only override readSampleData()", [&]
        {
            const std::vector<int> left  { 1000, 2000, 3000, 4000 };
            const std::vector<int> right { 5000, 6000, 7000, 8000 };
            TestReader reader ({ left, right }, false);

            std::vector<int> l (6, 1), r (6, 1);
            int* dests[] = { l.data(), nullptr };

            JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
            expect (reader.readSamples (dests, 2, 1, 2, 4));
            JUCE_END_IGNORE_DEPRECATION_WARNINGS

            expect (l == std::vector<int> { 1, 3000, 4000, 0, 0, 1 });
            expect (r == std::vector<int> (6, 1));
        });

        testCase ("clearSamplesBeyondAvailableLength limits a read to the available samples", [&]
        {
            constexpr int64 length = 10;
            constexpr auto numRequested = 4;

            // The distance from this position back to the end of the file doesn't fit in an int
            constexpr auto startBeyondIntRange = length - (int64) std::numeric_limits<int>::min() + 1;

            struct TestCase
            {
                int64 start;
                int numSamplesAvailable;
            };

            for (const auto& tc : { TestCase { 0,                     numRequested },
                                    TestCase { length - numRequested, numRequested },
                                    TestCase { length - 1,            1 },
                                    TestCase { length,                0 },
                                    TestCase { length + 1,            0 },
                                    TestCase { startBeyondIntRange,   0 } })
            {
                LengthRecordingReader reader { length };
                int samples[numRequested]{};
                int* channels[] { samples };

                JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
                expect (reader.readSamples (channels, (int) std::size (channels), 0, tc.start, numRequested));
                JUCE_END_IGNORE_DEPRECATION_WARNINGS

                expectEquals (reader.numSamplesAvailable, tc.numSamplesAvailable);
            }
        });
    }

private:
    // A reader implementing readSampleData(), whose data is either fixed point,
    // or float values stored in the int vectors
    struct TestReader final : public AudioFormatReader
    {
        TestReader (std::vector<std::vector<int>> data, bool isFloatingPoint)
            : AudioFormatReader (nullptr, "test"), channelData (std::move (data))
        {
            sampleRate = 44100.0;
            bitsPerSample = 32;
            usesFloatingPointData = isFloatingPoint;
            numChannels = (unsigned int) channelData.size();
            lengthInSamples = (int64) channelData.front().size();
        }

        bool readSampleData (ChannelsSlice& dest, int64 startSampleInFile) override
        {
            std::vector<const int*> channels;

            for (const auto& channel : channelData)
                channels.push_back (channel.data() + startSampleInFile);

            if (usesFloatingPointData)
                dest.writeSamplesFrom ({ Span<const float* const> (reinterpret_cast<const float* const*> (channels.data()), channels.size()), dest.getNumFramesRemaining() });
            else
                dest.writeSamplesFrom ({ Span<const int* const> (channels.data(), channels.size()), dest.getNumFramesRemaining() });

            return true;
        }

        std::vector<std::vector<int>> channelData;
    };

    // Mimics a reader that was written before readSampleData() was introduced
    struct LegacyReader final : public AudioFormatReader
    {
        explicit LegacyReader (std::vector<std::vector<int>> data)
            : AudioFormatReader (nullptr, "legacy"), channelData (std::move (data))
        {
            sampleRate = 44100.0;
            bitsPerSample = 32;
            usesFloatingPointData = false;
            numChannels = (unsigned int) channelData.size();
            lengthInSamples = (int64) channelData.front().size();
        }

        JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
        bool readSamples (int* const* destChannels,
                          int numDestChannels,
                          int startOffsetInDestBuffer,
                          int64 startSampleInFile,
                          int numSamples) override
        {
            clearSamplesBeyondAvailableLength (destChannels, numDestChannels, startOffsetInDestBuffer,
                                               startSampleInFile, numSamples, lengthInSamples);

            for (int ch = 0; ch < numDestChannels; ++ch)
                if (auto* dest = destChannels[ch])
                    for (int i = 0; i < numSamples; ++i)
                        dest[startOffsetInDestBuffer + i] = channelData[(size_t) ch][(size_t) startSampleInFile + (size_t) i];

            return true;
        }
        JUCE_END_IGNORE_DEPRECATION_WARNINGS

        std::vector<std::vector<int>> channelData;
    };

    // A legacy reader that records how many samples clearSamplesBeyondAvailableLength() left to read
    struct LengthRecordingReader final : public AudioFormatReader
    {
        explicit LengthRecordingReader (int64 lengthInSamplesIn)  : AudioFormatReader (nullptr, "Test")
        {
            lengthInSamples = lengthInSamplesIn;
            numChannels = 1;
        }

        JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
        bool readSamples (int* const* destChannels, int numDestChannels, int startOffsetInDestBuffer,
                          int64 startSampleInFile, int numSamples) override
        {
            clearSamplesBeyondAvailableLength (destChannels, numDestChannels, startOffsetInDestBuffer,
                                               startSampleInFile, numSamples, lengthInSamples);
            numSamplesAvailable = numSamples;
            return true;
        }
        JUCE_END_IGNORE_DEPRECATION_WARNINGS

        int numSamplesAvailable = 0;
    };

    static std::vector<int> reinterpretToInt (const std::vector<float>& floats)
    {
        std::vector<int> result (floats.size());
        memcpy (result.data(), floats.data(), floats.size() * sizeof (float));
        return result;
    }
};

static AudioFormatReaderTests audioFormatReaderTests;

#endif

} // namespace juce
