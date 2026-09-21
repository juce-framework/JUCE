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

namespace juce::detail
{

template <bool IsConst>
class ChannelsSliceImpl;

} // namespace juce::detail

namespace juce
{

using ConstChannelsSlice = detail::ChannelsSliceImpl<true>;
using ChannelsSlice      = detail::ChannelsSliceImpl<false>;

} // namespace juce

namespace juce::detail
{

template <typename SampleType>
static constexpr bool isSupportedSampleType = std::is_same_v<SampleType, int>
                                           || std::is_same_v<SampleType, float>
                                           || std::is_same_v<SampleType, double>;

template <typename SampleType>
using AudioDataFormatFor = std::conditional_t<std::is_same_v<SampleType, int>,   AudioData::Int32,
                           std::conditional_t<std::is_same_v<SampleType, float>, AudioData::Float32,
                                                                                 AudioData::Float64>>;

/** Wrapper type around a set of channel buffers holding int, float or double samples, with
    functions that can convert between the sample types on demand.

    It's used to encapsulate source and destination sample data to be passed to the
    AudioFormatReader and AudioFormatWriter functions. It allows reading any desired sample format
    from an AudioFormatReader or writing any available data into an AudioFormatWriter regardless of
    the sample type settings of the audio format object.

    For example, wrapping integral channel pointers into a ChannelsSlice object, and passing that to
    AudioFormatReader::readSampleData(), will write full 32-bit integer range values into the
    destination buffers, even if the audio file contains floating point samples.

    Similarly, wrapping floating point channel pointers into a ChannelsSlice object and passing that
    to AudioFormatWriter::writeSampleData(), will write correctly scaled integral values into
    an integral wav audio file.

    Fixed point samples use the full 32-bit integer range, and floating point
    samples are nominally in the range [-1.0, 1.0].

    Any of the channel pointers may be null. A null channel still counts towards
    getNumChannels(), but it's skipped when it's a destination, and it reads as
    silence when it's a source.

    @see AudioFormatReader::readSampleData, AudioFormatWriter::writeSampleData
*/
template <bool IsConst>
class ChannelsSliceImpl
{
public:
    template <typename SampleType>
    using Pointer = std::conditional_t<IsConst, const SampleType*, SampleType*>;

    using Channels = std::variant<Span<Pointer<int> const>,
                                  Span<Pointer<float> const>,
                                  Span<Pointer<double> const>>;

    /** Constructs a channel slice from a span of channel pointers, and the length of each
        channel in samples.

        Any of the channel pointers may be null, see the class description for how
        null channels are treated.
    */
    ChannelsSliceImpl (Channels channelsToUse, int64 numFrames)
        : channels (channelsToUse),
          endOffset (jmax (int64{}, numFrames))
    {
        jassert (numFrames >= 0);
    }

    /** Constructs a const channel slice from a mutable slice. */
    template <auto U = IsConst, std::enable_if_t<U, int> = 0>
    ChannelsSliceImpl (const ChannelsSlice& other)
        : channels (other.visitSampleChannels ([] (auto span) -> Channels { return toConstSpan (span); })),
          offset (other.getOffset()),
          endOffset (other.getEndOffset())
    {
    }

    /** Returns a copy of this slice advanced by the given number of frames, clamped to
        the slice's stored length. The number of frames must not be negative.
    */
    [[nodiscard]] ChannelsSliceImpl advanced (int64 numFrames) const
    {
        auto copy = *this;
        copy.skip (numFrames);
        return copy;
    }

    /** Returns a copy of this slice, with a new specified length in samples, clamped to the
        slice's stored length.
    */
    [[nodiscard]] ChannelsSliceImpl withClampedLengthInFrames (int64 numFrames) const
    {
        const auto clamped = jlimit (int64{}, getNumFramesRemaining(), numFrames);
        jassert (clamped == numFrames);
        auto copy = *this;
        copy.endOffset = copy.offset + clamped;
        return copy;
    }

    /** Returns the number of channels in this slice, including null ones. */
    size_t getNumChannels() const noexcept
    {
        return visitSampleChannels ([] (auto span) { return span.size(); });
    }

    /** Returns the length of this slice in samples. */
    int64 getNumFramesRemaining() const noexcept       { return endOffset - offset; }

    /** Moves the starting point of this slice forward by the specified number of samples,
        clamped to the slice's stored length. The number of frames must not be negative.
    */
    int64 skip (int64 numFrames)
    {
        const auto result = clampToRemaining (numFrames);
        offset += result;
        return result;
    }

    /** Returns the start position of this slice as an offset in samples from the original
        channel pointers used to construct this slice.
    */
    int64 getOffset() const { return offset; }

    /** Returns the end position of this slice as an offset in samples from the original channel
        pointers used to construct this slice.
    */
    int64 getEndOffset() const { return endOffset; }

    /** Returns the stored channel pointers of this slice.
    */
    Channels getChannels() const { return channels; }

    /** Calls the visitor with a Span of the stored channel pointers.

        The element type of the Span is a pointer to int, float or double, depending on
        the sample type that this slice was constructed with. The pointers are the
        original ones used to construct the slice, so getOffset() must be added to
        them to find the current position, and any of them may be null.
    */
    template <typename Visitor>
    auto visitSampleChannels (Visitor&& visitor) const
    {
        if (auto* intSpan = std::get_if<0> (&channels))
            return visitor (*intSpan);

        if (auto* floatSpan = std::get_if<1> (&channels))
            return visitor (*floatSpan);

        auto* doubleSpan = std::get_if<2> (&channels);
        jassert (doubleSpan != nullptr);
        return visitor (*doubleSpan);
    }

    /** Converts a block of samples and appends it to the destination channels.

        Channels are matched by index, so the first source channel is written to the
        first destination channel, and so on. If the source has fewer channels than
        this sink, or a source channel is null, the corresponding destination channels
        are filled with zeros.
    */
    template <auto U = IsConst, std::enable_if_t<! U, int> = 0>
    int64 writeSamplesFrom (ConstChannelsSlice source)
    {
        const auto numFrames = clampToRemaining (source.getNumFramesRemaining());

        source.visitSampleChannels ([&] (auto sourceSpan)
        {
            forEachChannel (numFrames, [&] (auto* destChannel, size_t channel, int64 numFramesToConvert)
            {
                const auto* sourceChannel = channel < sourceSpan.size() ? sourceSpan[channel] : nullptr;

                if (sourceChannel != nullptr)
                    convertSampleBlock (destChannel, sourceChannel + source.getOffset(), numFramesToConvert);
                else
                    zeromem (destChannel, (size_t) numFramesToConvert * sizeof (*destChannel));
            });
        });

        return skip (numFrames);
    }

    /** Appends a block of zero-valued samples to all destination channels.

        Null destination channels are skipped.

        @param numFrames    the number of frames to clear. This must not be
                            greater than getNumFramesRemaining().
    */
    template <auto U = IsConst, std::enable_if_t<! U, int> = 0>
    int64 writeSilence (int64 numFrames)
    {
        return skip (forEachChannel (numFrames, [] (auto* destChannel, size_t, int64 numFramesToClear)
        {
            zeromem (destChannel, (size_t) numFramesToClear * sizeof (*destChannel));
        }));
    }

    /** Converts a block of interleaved samples in one of the AudioData formats and
        appends it to the destination channels.

        Null destination channels are skipped. If there are fewer source channels than
        destination channels, the remaining destination channels are filled with zeros.

        @tparam SampleFormat        one of the AudioData sample format classes, e.g. AudioData::Int24
        @tparam Endianness          AudioData::LittleEndian, AudioData::BigEndian or AudioData::NativeEndian
        @param sourceData           the interleaved sample data
        @param numSourceChannels    the number of channels interleaved in sourceData
        @param numFrames            the number of frames to convert. This must not
                                    be greater than getNumFramesRemaining().
    */
    template <typename SampleFormat, typename Endianness, auto U = IsConst, std::enable_if_t<! U, int> = 0>
    int64 writeInterleavedSamplesFrom (const void* sourceData, int numSourceChannels, int64 numFrames)
    {
        using SourcePointer = AudioData::Pointer<SampleFormat, Endianness, AudioData::Interleaved, AudioData::Const>;

        return skip (forEachChannel (numFrames, [&] (auto* destChannel, size_t channel, int64 numFramesToConvert)
        {
            using DestType    = std::remove_pointer_t<decltype (destChannel)>;
            using DestPointer = AudioData::Pointer<detail::AudioDataFormatFor<DestType>,
                                                   AudioData::NativeEndian,
                                                   AudioData::NonInterleaved,
                                                   AudioData::NonConst>;

            if ((int) channel < numSourceChannels)
            {
                const auto sourceChannel = addBytesToPointer (sourceData,
                                                              (int) channel * SourcePointer::getBytesPerSample());

                const SourcePointer source (sourceChannel, numSourceChannels);
                DestPointer (destChannel).convertSamples (source, (int) numFramesToConvert);
            }
            else
            {
                zeromem (destChannel, (size_t) numFramesToConvert * sizeof (DestType));
            }
        }));
    }

    /** Converts a block of samples and writes it to a set of non-interleaved destination channels.

        Channels are matched by index, so the first source channel is written to the
        first destination channel, and so on. Null destination channels are skipped.
        If there are more destination channels than source channels, or a source
        channel is null, the corresponding destination channels are filled with zeros.
    */
    int64 readSamplesInto (ChannelsSlice dest)
    {
        return skip (dest.writeSamplesFrom (*this));
    }

    /** Converts a block of samples and writes it to an interleaved destination buffer
        in one of the AudioData formats.

        If there are more destination channels than source channels, or a source channel
        is null, the corresponding destination channels are filled with zeros.

        @tparam SampleFormat        one of the AudioData sample format classes, e.g. AudioData::Int24
        @tparam Endianness          AudioData::LittleEndian, AudioData::BigEndian or AudioData::NativeEndian
        @param destData             the buffer that receives the interleaved sample data
        @param numDestChannels      the number of channels to interleave into destData
        @param numFrames            the number of frames to convert. This must not
                                    be greater than getNumFramesRemaining().
    */
    template <typename SampleFormat, typename Endianness>
    int64 readInterleavedSamplesInto (void* destData, int numDestChannels, int64 numFrames)
    {
        using DestPointer = AudioData::Pointer<SampleFormat, Endianness, AudioData::Interleaved, AudioData::NonConst>;

        numFrames = clampToRemaining (numFrames);

        visitSampleChannels ([&] (auto sourceSpan)
        {
            using SourceType    = std::remove_cv_t<std::remove_reference_t<decltype (*sourceSpan[0])>>;
            using SourcePointer = AudioData::Pointer<detail::AudioDataFormatFor<SourceType>,
                                                     AudioData::NativeEndian,
                                                     AudioData::NonInterleaved,
                                                     AudioData::Const>;

            for (int channel = 0; channel < numDestChannels; ++channel)
            {
                const DestPointer dest (addBytesToPointer (destData, channel * DestPointer::getBytesPerSample()),
                                        numDestChannels);

                const auto* sourceChannel = (size_t) channel < sourceSpan.size() ? sourceSpan[(size_t) channel] : nullptr;

                if (sourceChannel != nullptr)
                    dest.convertSamples (SourcePointer (sourceChannel + getOffset()), (int) numFrames);
                else
                    dest.clearSamples ((int) numFrames);
            }
        });

        return skip (numFrames);
    }

private:
    template <typename SampleType>
    static Span<const SampleType* const> toConstSpan (Span<SampleType* const> span)
    {
        return Span<const SampleType* const> (span.data(), span.size());
    }

    template <typename DestType, typename SourceType>
    static void convertSampleBlock (DestType* dest, const SourceType* source, int64 numSamples)
    {
        if constexpr (std::is_same_v<DestType, SourceType>)
        {
            memcpy (dest, source, (size_t) numSamples * sizeof (DestType));
        }
        else if constexpr (std::is_same_v<DestType, float> && std::is_same_v<SourceType, int>)
        {
            // This produces exactly the same values as the AudioData conversion below, but
            // is vectorised. It's the most common conversion, used whenever fixed point
            // files are read into float buffers.
            FloatVectorOperations::convertFixedToFloat (dest, source, 1.0f / (float) 0x7fffffff, (int) numSamples);
        }
        else
        {
            using DestPointer   = AudioData::Pointer<AudioDataFormatFor<DestType>,   AudioData::NativeEndian, AudioData::NonInterleaved, AudioData::NonConst>;
            using SourcePointer = AudioData::Pointer<AudioDataFormatFor<SourceType>, AudioData::NativeEndian, AudioData::NonInterleaved, AudioData::Const>;

            DestPointer (dest).convertSamples (SourcePointer (source), (int) numSamples);
        }
    }

    int64 clampToRemaining (int64 numFrames) const
    {
        jassert (numFrames >= 0);
        return jlimit (int64{}, getNumFramesRemaining(), numFrames);
    }

    // Clamps numFrames to the remaining count then calls callback (channelPointer, channelIndex, numFrames)
    // for every non-null channel with channelPointer pointing at the current position
    template <typename Callback>
    int64 forEachChannel (int64 numFrames, Callback&& callback) const
    {
        numFrames = clampToRemaining (numFrames);

        visitSampleChannels ([&] (auto span)
        {
            for (size_t channel = 0; channel < span.size(); ++channel)
                if (auto* channelPointer = span[channel])
                    callback (channelPointer + offset, channel, numFrames);
        });

        return numFrames;
    }

    Channels channels;
    int64 offset = 0, endOffset = 0;
};

} // namespace juce::detail
