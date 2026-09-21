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

//==============================================================================
#if JUCE_UNIT_TESTS

class ChannelsSliceTests final : public UnitTest
{
public:
    ChannelsSliceTests() : UnitTest ("ChannelsSlice", UnitTestCategories::audio) {}

    void runTest() override
    {
        const auto intToDouble = [] (int value) { return (double) value / (1.0 + (double) 0x7fffffff); };
        const auto intToFloat  = [&] (int value) { return (float) intToDouble (value); };

        const std::vector<int>    intSamples    { std::numeric_limits<int>::min(), -1234567, -1, 0, 1, 1234567, std::numeric_limits<int>::max() };
        const std::vector<float>  floatSamples  { -1.0f, -0.1f, 0.0f, 0.1f, 0.7f, 1.0f, 2.5f };
        const std::vector<double> doubleSamples { -1.0, -0.87654321098765, -0.321098765432, 0.0, 0.12345678901234, 0.5, 1.0 };

        testCase ("Samples of the same type are copied unchanged", [&]
        {
            expect (convert<int>    (intSamples)    == intSamples);
            expect (convert<float>  (floatSamples)  == floatSamples);
            expect (convert<double> (doubleSamples) == doubleSamples);
        });

        testCase ("Fixed point samples are normalised when converted to floating point", [&]
        {
            const auto asFloat  = convert<float>  (intSamples);
            const auto asDouble = convert<double> (intSamples);

            for (auto [index, value] : enumerate (intSamples, size_t{}))
            {
                expect (exactlyEqual (asFloat[index],  intToFloat  (value)));
                expect (exactlyEqual (asDouble[index], intToDouble (value)));
            }
        });

        testCase ("Floating point samples are scaled and clipped when converted to fixed point", [&]
        {
            const auto fromFloat  = convert<int> (floatSamples);
            const auto fromDouble = convert<int> (doubleSamples);

            for (auto [index, value] : enumerate (floatSamples, size_t{}))
                expect (fromFloat[index] == roundToInt (jlimit (-1.0, 1.0, (double) value) * (double) 0x7fffffff));

            for (auto [index, value] : enumerate (doubleSamples, size_t{}))
                expect (fromDouble[index] == roundToInt (jlimit (-1.0, 1.0, value) * (double) 0x7fffffff));
        });

        testCase ("Floating point samples are converted between precisions", [&]
        {
            const auto asDouble = convert<double> (floatSamples);
            const auto asFloat  = convert<float>  (doubleSamples);

            for (auto [index, value] : enumerate (floatSamples, size_t{}))
                expect (exactlyEqual (asDouble[index], (double) value));

            for (auto [index, value] : enumerate (doubleSamples, size_t{}))
                expect (exactlyEqual (asFloat[index], (float) value));
        });

        testCase ("Interleaved packed samples are deinterleaved and converted", [&]
        {
            // Two channels of 24-bit big-endian samples: left is 0x400000 (0.5) and
            // right is 0xc00000 (-0.5), followed by 0x000100 and 0xffff00
            const uint8 int24BigEndian[] = { 0x40, 0x00, 0x00,   0xc0, 0x00, 0x00,
                                             0x00, 0x01, 0x00,   0xff, 0xff, 0x00 };

            std::vector<int> left (2), right (2);
            int* intChannels[] = { left.data(), right.data() };
            ChannelsSlice toInt (Span<int* const> (intChannels, 2), 2);
            toInt.writeInterleavedSamplesFrom<AudioData::Int24, AudioData::BigEndian> (int24BigEndian, 2, 2);

            expect (left  == std::vector<int> { 0x40000000, 0x00010000 });
            expect (right == std::vector<int> { (int) 0xc0000000, (int) 0xffff0000 });

            std::vector<float> leftFloat (2), rightFloat (2);
            float* floatChannels[] = { leftFloat.data(), rightFloat.data() };
            ChannelsSlice toFloat (Span<float* const> (floatChannels, 2), 2);
            toFloat.writeInterleavedSamplesFrom<AudioData::Int24, AudioData::BigEndian> (int24BigEndian, 2, 2);

            expect (exactlyEqual (leftFloat[0],  0.5f));
            expect (exactlyEqual (rightFloat[0], -0.5f));
            expect (exactlyEqual (leftFloat[1],  intToFloat (0x00010000)));
            expect (exactlyEqual (rightFloat[1], intToFloat ((int) 0xffff0000)));

            // Two channels of little-endian 16-bit samples read into a single destination channel
            const int16 int16LittleEndian[] = { 0x4000, -0x4000, 0x0001, -1 };
            std::vector<double> mono (2);
            double* doubleChannels[] = { mono.data() };
            ChannelsSlice toDouble (Span<double* const> (doubleChannels, 1), 2);
            toDouble.writeInterleavedSamplesFrom<AudioData::Int16, AudioData::LittleEndian> (int16LittleEndian, 2, 2);

            expect (exactlyEqual (mono[0], 0.5));
            expect (exactlyEqual (mono[1], intToDouble (0x00010000)));
        });

        testCase ("Consecutive writes are appended and honour the start offset", [&]
        {
            std::vector<float> destination (10, 42.0f);
            float* destChannels[] = { destination.data() };
            auto converter = ChannelsSlice (Span<float* const> (destChannels, 1), 8).advanced (2);

            expect (converter.getNumChannels() == 1);
            expect (converter.getNumFramesRemaining() == 6);

            const int first[]  = { 1 << 30, 1 << 29 };
            const int second[] = { 1 << 28 };
            const int* firstChannels[]  = { first };
            const int* secondChannels[] = { second };

            converter.writeSamplesFrom ({ Span<const int* const> (firstChannels, 1), 2 });
            expect (converter.getNumFramesRemaining() == 4);

            converter.writeSilence (1);
            converter.writeSamplesFrom ({ Span<const int* const> (secondChannels, 1), 1 });
            converter.writeSilence (converter.getNumFramesRemaining());
            expect (converter.getNumFramesRemaining() == 0);

            const std::vector<float> expected { 42.0f, 42.0f, 0.5f, 0.25f, 0.0f, 0.125f, 0.0f, 0.0f, 42.0f, 42.0f };
            expect (destination == expected);
        });

        testCase ("Writes can start at an offset into the source channels", [&]
        {
            const int source[] = { 1 << 30, 1 << 29, 1 << 28, 1 << 27 };
            const int* sourceChannels[] = { source };

            std::vector<float> destination (2);
            float* destChannels[] = { destination.data() };
            ChannelsSlice converter (Span<float* const> (destChannels, 1), 2);
            converter.writeSamplesFrom (ConstChannelsSlice { Span<const int* const> (sourceChannels, 1), 4 }.advanced (1));

            expect (destination == std::vector<float> { 0.25f, 0.125f });
        });

        testCase ("A nested sink writes into the next samples of its parent", [&]
        {
            std::vector<int> destination (8, 1);
            int* destChannels[] = { destination.data() };
            auto converter = ChannelsSlice { Span<int* const> (destChannels, 1), 7 }.advanced (1);
            converter.writeSilence (1);

            {
                auto nested = ChannelsSlice { converter }.withClampedLengthInFrames (3);
                expect (nested.getNumChannels() == 1);
                expect (nested.getNumFramesRemaining() == 3);

                const int samples[] = { 2, 3 };
                const int* sourceChannels[] = { samples };
                nested.writeSamplesFrom ({ Span<const int* const> (sourceChannels, 1), 2 });
                expect (nested.getNumFramesRemaining() == 1);
            }

            expect (converter.getNumFramesRemaining() == 5);
            converter.skip (3);
            expect (converter.getNumFramesRemaining() == 2);
            converter.writeSilence (converter.getNumFramesRemaining());

            expect (destination == std::vector<int> { 1, 0, 2, 3, 1, 0, 0, 1 });
        });

        testCase ("Null destination channels are skipped and missing source channels are cleared", [&]
        {
            std::vector<double> second (4, 1.0), third (4, 1.0);
            double* destChannels[] = { nullptr, second.data(), third.data() };
            ChannelsSlice converter (Span<double* const> (destChannels, 3), 4);

            const float left[]  = { 0.5f, 0.5f, 0.5f, 0.5f };
            const float right[] = { 0.25f, 0.25f, 0.25f, 0.25f };
            const float* sourceChannels[] = { left, right };

            converter.writeSamplesFrom ({ Span<const float* const> (sourceChannels, 2), 4 });

            expect (second == std::vector<double> (4, 0.25));
            expect (third  == std::vector<double> (4, 0.0));
        });

        testCase ("Null source channels are written as silence", [&]
        {
            std::vector<double> first (4, 1.0), second (4, 1.0);
            double* destChannels[] = { first.data(), second.data() };
            ChannelsSlice converter (Span<double* const> (destChannels, 2), 4);

            const float left[] = { 0.5f, 0.5f, 0.5f, 0.5f };
            const float* sourceChannels[] = { left, nullptr };

            converter.writeSamplesFrom ({ Span<const float* const> (sourceChannels, 2), 4 });

            expect (first  == std::vector<double> (4, 0.5));
            expect (second == std::vector<double> (4, 0.0));
        });
    }

private:
    template <typename DestType, typename SourceType>
    static std::vector<DestType> convert (const std::vector<SourceType>& source)
    {
        std::vector<DestType> result (source.size());
        DestType* destChannels[] = { result.data() };
        const SourceType* sourceChannels[] = { source.data() };

        ChannelsSlice converter (Span<DestType* const> (destChannels, 1), (int64) source.size());
        converter.writeSamplesFrom ({ Span<const SourceType* const> (sourceChannels, 1), (int64) source.size() });

        return result;
    }
};

static ChannelsSliceTests channelsSliceTests;

//==============================================================================
class ConstChannelsSliceTests final : public UnitTest
{
public:
    ConstChannelsSliceTests() : UnitTest ("ConstChannelsSlice", UnitTestCategories::audio) {}

    void runTest() override
    {
        const auto intToDouble = [] (int value) { return (double) value / (1.0 + (double) 0x7fffffff); };
        const auto intToFloat  = [&] (int value) { return (float) intToDouble (value); };

        testCase ("Reading from a source produces the same result as writing to a sink", [&]
        {
            const std::vector<int>    intSamples    { std::numeric_limits<int>::min(), -1234567, -1, 0, 1, 1234567, std::numeric_limits<int>::max() };
            const std::vector<float>  floatSamples  { -1.0f, -0.1f, 0.0f, 0.1f, 0.7f, 1.0f, 2.5f };
            const std::vector<double> doubleSamples { -1.0, -0.87654321098765, -0.321098765432, 0.0, 0.12345678901234, 0.5, 1.0 };

            expect (convertViaSource<int>    (intSamples)    == convertViaSink<int>    (intSamples));
            expect (convertViaSource<float>  (intSamples)    == convertViaSink<float>  (intSamples));
            expect (convertViaSource<double> (intSamples)    == convertViaSink<double> (intSamples));
            expect (convertViaSource<int>    (floatSamples)  == convertViaSink<int>    (floatSamples));
            expect (convertViaSource<float>  (floatSamples)  == convertViaSink<float>  (floatSamples));
            expect (convertViaSource<double> (floatSamples)  == convertViaSink<double> (floatSamples));
            expect (convertViaSource<int>    (doubleSamples) == convertViaSink<int>    (doubleSamples));
            expect (convertViaSource<float>  (doubleSamples) == convertViaSink<float>  (doubleSamples));
            expect (convertViaSource<double> (doubleSamples) == convertViaSink<double> (doubleSamples));
        });

        testCase ("Samples are converted and interleaved into packed formats", [&]
        {
            const float left[]  = { 0.5f, intToFloat (0x00010000) };
            const float right[] = { -0.5f, intToFloat ((int) 0xffff0000) };
            const float* sourceChannels[] = { left, right };

            // Two channels of 24-bit big-endian samples
            std::vector<uint8> int24BigEndian (12, 0xaa);
            ConstChannelsSlice fromFloat (Span<const float* const> (sourceChannels, 2), 2);
            fromFloat.readInterleavedSamplesInto<AudioData::Int24, AudioData::BigEndian> (int24BigEndian.data(), 2, 2);

            expect (int24BigEndian == std::vector<uint8> { 0x40, 0x00, 0x00,   0xc0, 0x00, 0x00,
                                                           0x00, 0x01, 0x00,   0xff, 0xff, 0x00 });

            // Three channels of little-endian 16-bit samples from a two channel source: the
            // third channel is cleared
            std::vector<int16> int16LittleEndian (6, 0x1234);
            ConstChannelsSlice fromFloatAgain (Span<const float* const> (sourceChannels, 2), 2);
            fromFloatAgain.readInterleavedSamplesInto<AudioData::Int16, AudioData::LittleEndian> (int16LittleEndian.data(), 3, 2);

            expect (int16LittleEndian == std::vector<int16> { 0x4000, -0x4000, 0,   0x0001, -1, 0 });
            expect (fromFloatAgain.getNumFramesRemaining() == 0);
        });

        testCase ("Consecutive reads from a source advance through its channels", [&]
        {
            const int source[] = { 0, 1 << 30, 1 << 29, 1 << 28, 1 << 27, 0 };
            const int* sourceChannels[] = { source };
            auto converter = ConstChannelsSlice { Span<const int* const> (sourceChannels, 1), 5 }.advanced (1);

            expect (converter.getNumChannels() == 1);
            expect (converter.getNumFramesRemaining() == 4);

            std::vector<float> first (2), second (1);
            float* firstChannels[]  = { first.data() };
            float* secondChannels[] = { second.data() };

            converter.readSamplesInto ({ Span<float* const> (firstChannels, 1), 2 });
            expect (converter.getNumFramesRemaining() == 2);

            converter.skip (1);
            converter.readSamplesInto ({ Span<float* const> (secondChannels, 1), 1 });
            expect (converter.getNumFramesRemaining() == 0);

            expect (first  == std::vector<float> { 0.5f, 0.25f });
            expect (second == std::vector<float> { 0.0625f });
        });

        testCase ("A nested source reads the next samples of its parent", [&]
        {
            const int source[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
            const int* sourceChannels[] = { source };
            auto converter = ConstChannelsSlice { Span<const int* const> (sourceChannels, 1), 7 }.advanced (1);
            converter.skip (1);

            std::vector<int> destination (2);
            int* destChannels[] = { destination.data() };

            {
                auto nested = ConstChannelsSlice { converter }.withClampedLengthInFrames (3);
                expect (nested.getNumChannels() == 1);
                expect (nested.getNumFramesRemaining() == 3);

                nested.readSamplesInto ({ Span<int* const> (destChannels, 1), 2 });
                expect (nested.getNumFramesRemaining() == 1);
            }

            expect (destination == std::vector<int> { 2, 3 });
            expect (converter.getNumFramesRemaining() == 5);
            converter.skip (3);
            expect (converter.getNumFramesRemaining() == 2);
        });

        testCase ("Null destination channels are skipped and missing source channels are cleared", [&]
        {
            const float left[]  = { 0.5f, 0.5f, 0.5f, 0.5f };
            const float right[] = { 0.25f, 0.25f, 0.25f, 0.25f };
            const float* sourceChannels[] = { left, right };

            std::vector<double> second (4, 1.0), third (4, 1.0);
            double* destChannels[] = { nullptr, second.data(), third.data() };
            ConstChannelsSlice converter (Span<const float* const> (sourceChannels, 2), 4);

            converter.readSamplesInto ({ Span<double* const> (destChannels, 3), 4 });

            expect (second == std::vector<double> (4, 0.25));
            expect (third  == std::vector<double> (4, 0.0));
        });

        testCase ("A const slice can be constructed from a mutable slice", [&]
        {
            float samples[] = { 0.1f, 0.2f, 0.3f, 0.4f };
            float* channels[] = { samples };
            const auto mutableSlice = ChannelsSlice (Span<float* const> (channels, 1), 4).advanced (1);

            ConstChannelsSlice constSlice (mutableSlice);
            expect (constSlice.getNumChannels() == 1);
            expect (constSlice.getOffset() == 1);
            expect (constSlice.getNumFramesRemaining() == 3);

            std::vector<double> viaConst (3);
            double* viaConstChannels[] = { viaConst.data() };
            constSlice.readSamplesInto ({ Span<double* const> (viaConstChannels, 1), 3 });

            expect (viaConst == std::vector<double> { (double) 0.2f, (double) 0.3f, (double) 0.4f });

            // Reading from a mutable slice converts it to a const slice internally
            std::vector<double> viaMutable (3);
            double* viaMutableChannels[] = { viaMutable.data() };
            auto mutableCopy = mutableSlice;
            mutableCopy.readSamplesInto ({ Span<double* const> (viaMutableChannels, 1), 3 });

            expect (viaMutable == viaConst);
            expect (mutableCopy.getNumFramesRemaining() == 0);
        });

        testCase ("Null source channels are read as silence", [&]
        {
            const float left[] = { 0.5f, 0.5f, 0.5f, 0.5f };
            const float* sourceChannels[] = { left, nullptr };
            const Span<const float* const> sourceSpan (sourceChannels, 2);

            std::vector<double> first (4, 1.0), second (4, 1.0);
            double* destChannels[] = { first.data(), second.data() };

            ConstChannelsSlice (sourceSpan, 4).readSamplesInto ({ Span<double* const> (destChannels, 2), 4 });

            expect (first  == std::vector<double> (4, 0.5));
            expect (second == std::vector<double> (4, 0.0));

            std::vector<float> interleaved (8, 1.0f);
            ConstChannelsSlice (sourceSpan, 4).readInterleavedSamplesInto<AudioData::Float32, AudioData::NativeEndian> (interleaved.data(), 2, 4);

            expect (interleaved == std::vector<float> { 0.5f, 0.0f, 0.5f, 0.0f, 0.5f, 0.0f, 0.5f, 0.0f });
        });
    }

private:
    template <typename DestType, typename SourceType>
    static std::vector<DestType> convertViaSink (const std::vector<SourceType>& source)
    {
        std::vector<DestType> result (source.size());
        DestType* destChannels[] = { result.data() };
        const SourceType* sourceChannels[] = { source.data() };

        ChannelsSlice converter (Span<DestType* const> (destChannels, 1), (int64) source.size());
        converter.writeSamplesFrom ({ Span<const SourceType* const> (sourceChannels, 1), (int64) source.size() });

        return result;
    }

    template <typename DestType, typename SourceType>
    static std::vector<DestType> convertViaSource (const std::vector<SourceType>& source)
    {
        std::vector<DestType> result (source.size());
        DestType* destChannels[] = { result.data() };
        const SourceType* sourceChannels[] = { source.data() };

        ConstChannelsSlice converter (Span<const SourceType* const> (sourceChannels, 1), (int64) source.size());
        converter.readSamplesInto ({ Span<DestType* const> (destChannels, 1), (int64) source.size() });

        return result;
    }
};

static ConstChannelsSliceTests constChannelsSliceTests;

#endif

} // namespace juce
