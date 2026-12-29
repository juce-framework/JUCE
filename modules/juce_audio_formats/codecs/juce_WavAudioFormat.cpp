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

static auto getValueWithDefault (const StringMap& m, const String& key, const String& fallback = {})
{
    const auto iter = m.find (key);
    return iter != m.cend() ? iter->second : fallback;
}

static const char* const wavFormatName = "WAV file";

//==============================================================================
const char* const WavAudioFormat::bwavDescription      = "bwav description";
const char* const WavAudioFormat::bwavOriginator       = "bwav originator";
const char* const WavAudioFormat::bwavOriginatorRef    = "bwav originator ref";
const char* const WavAudioFormat::bwavOriginationDate  = "bwav origination date";
const char* const WavAudioFormat::bwavOriginationTime  = "bwav origination time";
const char* const WavAudioFormat::bwavTimeReference    = "bwav time reference";
const char* const WavAudioFormat::bwavCodingHistory    = "bwav coding history";

StringPairArray WavAudioFormat::createBWAVMetadata (const String& description,
                                                    const String& originator,
                                                    const String& originatorRef,
                                                    Time date,
                                                    int64 timeReferenceSamples,
                                                    const String& codingHistory)
{
    StringPairArray m;

    m.set (bwavDescription, description);
    m.set (bwavOriginator, originator);
    m.set (bwavOriginatorRef, originatorRef);
    m.set (bwavOriginationDate, date.formatted ("%Y-%m-%d"));
    m.set (bwavOriginationTime, date.formatted ("%H:%M:%S"));
    m.set (bwavTimeReference, String (timeReferenceSamples));
    m.set (bwavCodingHistory, codingHistory);

    return m;
}

const char* const WavAudioFormat::acidOneShot          = "acid one shot";
const char* const WavAudioFormat::acidRootSet          = "acid root set";
const char* const WavAudioFormat::acidStretch          = "acid stretch";
const char* const WavAudioFormat::acidDiskBased        = "acid disk based";
const char* const WavAudioFormat::acidizerFlag         = "acidizer flag";
const char* const WavAudioFormat::acidRootNote         = "acid root note";
const char* const WavAudioFormat::acidBeats            = "acid beats";
const char* const WavAudioFormat::acidDenominator      = "acid denominator";
const char* const WavAudioFormat::acidNumerator        = "acid numerator";
const char* const WavAudioFormat::acidTempo            = "acid tempo";

const char* const WavAudioFormat::riffInfoArchivalLocation      = "IARL";
const char* const WavAudioFormat::riffInfoArtist                = "IART";
const char* const WavAudioFormat::riffInfoBaseURL               = "IBSU";
const char* const WavAudioFormat::riffInfoCinematographer       = "ICNM";
const char* const WavAudioFormat::riffInfoComment               = "CMNT";
const char* const WavAudioFormat::riffInfoComment2              = "ICMT";
const char* const WavAudioFormat::riffInfoComments              = "COMM";
const char* const WavAudioFormat::riffInfoCommissioned          = "ICMS";
const char* const WavAudioFormat::riffInfoCopyright             = "ICOP";
const char* const WavAudioFormat::riffInfoCostumeDesigner       = "ICDS";
const char* const WavAudioFormat::riffInfoCountry               = "ICNT";
const char* const WavAudioFormat::riffInfoCropped               = "ICRP";
const char* const WavAudioFormat::riffInfoDateCreated           = "ICRD";
const char* const WavAudioFormat::riffInfoDateTimeOriginal      = "IDIT";
const char* const WavAudioFormat::riffInfoDefaultAudioStream    = "ICAS";
const char* const WavAudioFormat::riffInfoDimension             = "IDIM";
const char* const WavAudioFormat::riffInfoDirectory             = "DIRC";
const char* const WavAudioFormat::riffInfoDistributedBy         = "IDST";
const char* const WavAudioFormat::riffInfoDotsPerInch           = "IDPI";
const char* const WavAudioFormat::riffInfoEditedBy              = "IEDT";
const char* const WavAudioFormat::riffInfoEighthLanguage        = "IAS8";
const char* const WavAudioFormat::riffInfoEncodedBy             = "CODE";
const char* const WavAudioFormat::riffInfoEndTimecode           = "TCDO";
const char* const WavAudioFormat::riffInfoEngineer              = "IENG";
const char* const WavAudioFormat::riffInfoFifthLanguage         = "IAS5";
const char* const WavAudioFormat::riffInfoFirstLanguage         = "IAS1";
const char* const WavAudioFormat::riffInfoFourthLanguage        = "IAS4";
const char* const WavAudioFormat::riffInfoGenre                 = "GENR";
const char* const WavAudioFormat::riffInfoKeywords              = "IKEY";
const char* const WavAudioFormat::riffInfoLanguage              = "LANG";
const char* const WavAudioFormat::riffInfoLength                = "TLEN";
const char* const WavAudioFormat::riffInfoLightness             = "ILGT";
const char* const WavAudioFormat::riffInfoLocation              = "LOCA";
const char* const WavAudioFormat::riffInfoLogoIconURL           = "ILIU";
const char* const WavAudioFormat::riffInfoLogoURL               = "ILGU";
const char* const WavAudioFormat::riffInfoMedium                = "IMED";
const char* const WavAudioFormat::riffInfoMoreInfoBannerImage   = "IMBI";
const char* const WavAudioFormat::riffInfoMoreInfoBannerURL     = "IMBU";
const char* const WavAudioFormat::riffInfoMoreInfoText          = "IMIT";
const char* const WavAudioFormat::riffInfoMoreInfoURL           = "IMIU";
const char* const WavAudioFormat::riffInfoMusicBy               = "IMUS";
const char* const WavAudioFormat::riffInfoNinthLanguage         = "IAS9";
const char* const WavAudioFormat::riffInfoNumberOfParts         = "PRT2";
const char* const WavAudioFormat::riffInfoOrganisation          = "TORG";
const char* const WavAudioFormat::riffInfoPart                  = "PRT1";
const char* const WavAudioFormat::riffInfoProducedBy            = "IPRO";
const char* const WavAudioFormat::riffInfoProductName           = "IPRD";
const char* const WavAudioFormat::riffInfoProductionDesigner    = "IPDS";
const char* const WavAudioFormat::riffInfoProductionStudio      = "ISDT";
const char* const WavAudioFormat::riffInfoRate                  = "RATE";
const char* const WavAudioFormat::riffInfoRated                 = "AGES";
const char* const WavAudioFormat::riffInfoRating                = "IRTD";
const char* const WavAudioFormat::riffInfoRippedBy              = "IRIP";
const char* const WavAudioFormat::riffInfoSecondaryGenre        = "ISGN";
const char* const WavAudioFormat::riffInfoSecondLanguage        = "IAS2";
const char* const WavAudioFormat::riffInfoSeventhLanguage       = "IAS7";
const char* const WavAudioFormat::riffInfoSharpness             = "ISHP";
const char* const WavAudioFormat::riffInfoSixthLanguage         = "IAS6";
const char* const WavAudioFormat::riffInfoSoftware              = "ISFT";
const char* const WavAudioFormat::riffInfoSoundSchemeTitle      = "DISP";
const char* const WavAudioFormat::riffInfoSource                = "ISRC";
const char* const WavAudioFormat::riffInfoSourceFrom            = "ISRF";
const char* const WavAudioFormat::riffInfoStarring_ISTR         = "ISTR";
const char* const WavAudioFormat::riffInfoStarring_STAR         = "STAR";
const char* const WavAudioFormat::riffInfoStartTimecode         = "TCOD";
const char* const WavAudioFormat::riffInfoStatistics            = "STAT";
const char* const WavAudioFormat::riffInfoSubject               = "ISBJ";
const char* const WavAudioFormat::riffInfoTapeName              = "TAPE";
const char* const WavAudioFormat::riffInfoTechnician            = "ITCH";
const char* const WavAudioFormat::riffInfoThirdLanguage         = "IAS3";
const char* const WavAudioFormat::riffInfoTimeCode              = "ISMP";
const char* const WavAudioFormat::riffInfoTitle                 = "INAM";
const char* const WavAudioFormat::riffInfoTrackNo               = "IPRT";
const char* const WavAudioFormat::riffInfoTrackNumber           = "TRCK";
const char* const WavAudioFormat::riffInfoURL                   = "TURL";
const char* const WavAudioFormat::riffInfoVegasVersionMajor     = "VMAJ";
const char* const WavAudioFormat::riffInfoVegasVersionMinor     = "VMIN";
const char* const WavAudioFormat::riffInfoVersion               = "TVER";
const char* const WavAudioFormat::riffInfoWatermarkURL          = "IWMU";
const char* const WavAudioFormat::riffInfoWrittenBy             = "IWRI";
const char* const WavAudioFormat::riffInfoYear                  = "YEAR";

const char* const WavAudioFormat::aswgContentType               = "contentType";
const char* const WavAudioFormat::aswgProject                   = "project";
const char* const WavAudioFormat::aswgOriginator                = "originator";
const char* const WavAudioFormat::aswgOriginatorStudio          = "originatorStudio";
const char* const WavAudioFormat::aswgNotes                     = "notes";
const char* const WavAudioFormat::aswgSession                   = "session";
const char* const WavAudioFormat::aswgState                     = "state";
const char* const WavAudioFormat::aswgEditor                    = "editor";
const char* const WavAudioFormat::aswgMixer                     = "mixer";
const char* const WavAudioFormat::aswgFxChainName               = "fxChainName";
const char* const WavAudioFormat::aswgChannelConfig             = "channelConfig";
const char* const WavAudioFormat::aswgAmbisonicFormat           = "ambisonicFormat";
const char* const WavAudioFormat::aswgAmbisonicChnOrder         = "ambisonicChnOrder";
const char* const WavAudioFormat::aswgAmbisonicNorm             = "ambisonicNorm";
const char* const WavAudioFormat::aswgMicType                   = "micType";
const char* const WavAudioFormat::aswgMicConfig                 = "micConfig";
const char* const WavAudioFormat::aswgMicDistance               = "micDistance";
const char* const WavAudioFormat::aswgRecordingLoc              = "recordingLoc";
const char* const WavAudioFormat::aswgIsDesigned                = "isDesigned";
const char* const WavAudioFormat::aswgRecEngineer               = "recEngineer";
const char* const WavAudioFormat::aswgRecStudio                 = "recStudio";
const char* const WavAudioFormat::aswgImpulseLocation           = "impulseLocation";
const char* const WavAudioFormat::aswgCategory                  = "category";
const char* const WavAudioFormat::aswgSubCategory               = "subCategory";
const char* const WavAudioFormat::aswgCatId                     = "catId";
const char* const WavAudioFormat::aswgUserCategory              = "userCategory";
const char* const WavAudioFormat::aswgUserData                  = "userData";
const char* const WavAudioFormat::aswgVendorCategory            = "vendorCategory";
const char* const WavAudioFormat::aswgFxName                    = "fxName";
const char* const WavAudioFormat::aswgLibrary                   = "library";
const char* const WavAudioFormat::aswgCreatorId                 = "creatorId";
const char* const WavAudioFormat::aswgSourceId                  = "sourceId";
const char* const WavAudioFormat::aswgRmsPower                  = "rmsPower";
const char* const WavAudioFormat::aswgLoudness                  = "loudness";
const char* const WavAudioFormat::aswgLoudnessRange             = "loudnessRange";
const char* const WavAudioFormat::aswgMaxPeak                   = "maxPeak";
const char* const WavAudioFormat::aswgSpecDensity               = "specDensity";
const char* const WavAudioFormat::aswgZeroCrossRate             = "zeroCrossRate";
const char* const WavAudioFormat::aswgPapr                      = "papr";
const char* const WavAudioFormat::aswgText                      = "text";
const char* const WavAudioFormat::aswgEfforts                   = "efforts";
const char* const WavAudioFormat::aswgEffortType                = "effortType";
const char* const WavAudioFormat::aswgProjection                = "projection";
const char* const WavAudioFormat::aswgLanguage                  = "language";
const char* const WavAudioFormat::aswgTimingRestriction         = "timingRestriction";
const char* const WavAudioFormat::aswgCharacterName             = "characterName";
const char* const WavAudioFormat::aswgCharacterGender           = "characterGender";
const char* const WavAudioFormat::aswgCharacterAge              = "characterAge";
const char* const WavAudioFormat::aswgCharacterRole             = "characterRole";
const char* const WavAudioFormat::aswgActorName                 = "actorName";
const char* const WavAudioFormat::aswgActorGender               = "actorGender";
const char* const WavAudioFormat::aswgDirector                  = "director";
const char* const WavAudioFormat::aswgDirection                 = "direction";
const char* const WavAudioFormat::aswgFxUsed                    = "fxUsed";
const char* const WavAudioFormat::aswgUsageRights               = "usageRights";
const char* const WavAudioFormat::aswgIsUnion                   = "isUnion";
const char* const WavAudioFormat::aswgAccent                    = "accent";
const char* const WavAudioFormat::aswgEmotion                   = "emotion";
const char* const WavAudioFormat::aswgComposor                  = "composor";
const char* const WavAudioFormat::aswgArtist                    = "artist";
const char* const WavAudioFormat::aswgSongTitle                 = "songTitle";
const char* const WavAudioFormat::aswgGenre                     = "genre";
const char* const WavAudioFormat::aswgSubGenre                  = "subGenre";
const char* const WavAudioFormat::aswgProducer                  = "producer";
const char* const WavAudioFormat::aswgMusicSup                  = "musicSup";
const char* const WavAudioFormat::aswgInstrument                = "instrument";
const char* const WavAudioFormat::aswgMusicPublisher            = "musicPublisher";
const char* const WavAudioFormat::aswgRightsOwner               = "rightsOwner";
const char* const WavAudioFormat::aswgIsSource                  = "isSource";
const char* const WavAudioFormat::aswgIsLoop                    = "isLoop";
const char* const WavAudioFormat::aswgIntensity                 = "intensity";
const char* const WavAudioFormat::aswgIsFinal                   = "isFinal";
const char* const WavAudioFormat::aswgOrderRef                  = "orderRef";
const char* const WavAudioFormat::aswgIsOst                     = "isOst";
const char* const WavAudioFormat::aswgIsCinematic               = "isCinematic";
const char* const WavAudioFormat::aswgIsLicensed                = "isLicensed";
const char* const WavAudioFormat::aswgIsDiegetic                = "isDiegetic";
const char* const WavAudioFormat::aswgMusicVersion              = "musicVersion";
const char* const WavAudioFormat::aswgIsrcId                    = "isrcId";
const char* const WavAudioFormat::aswgTempo                     = "tempo";
const char* const WavAudioFormat::aswgTimeSig                   = "timeSig";
const char* const WavAudioFormat::aswgInKey                     = "inKey";
const char* const WavAudioFormat::aswgBillingCode               = "billingCode";
const char* const WavAudioFormat::aswgVersion                   = "IXML_VERSION";

const char* const WavAudioFormat::ISRC                                  = "ISRC";
const char* const WavAudioFormat::internationalStandardRecordingCode    = "international standard recording code";
const char* const WavAudioFormat::tracktionLoopInfo                     = "tracktion loop info";

//==============================================================================
namespace WavFileHelpers
{
    constexpr inline int chunkName (const char* name) noexcept         { return (int) ByteOrder::littleEndianInt (name); }
    constexpr inline size_t roundUpSize (size_t sz) noexcept           { return (sz + 3) & ~3u; }

    constexpr uint32 maxMetadataChunkSize = 16 * 1024 * 1024;

    #if JUCE_MSVC
     #pragma pack (push, 1)
    #endif

    struct BWAVChunk
    {
        char description[256];
        char originator[32];
        char originatorRef[32];
        char originationDate[10];
        char originationTime[8];
        uint32 timeRefLow;
        uint32 timeRefHigh;
        uint16 version;
        uint8 umid[64];
        uint8 reserved[190];
        char codingHistory[1];

        void copyTo (StringMap& values, const int totalSize) const
        {
            values[WavAudioFormat::bwavDescription]     = String::fromUTF8 (description,     sizeof (description));
            values[WavAudioFormat::bwavOriginator]      = String::fromUTF8 (originator,      sizeof (originator));
            values[WavAudioFormat::bwavOriginatorRef]   = String::fromUTF8 (originatorRef,   sizeof (originatorRef));
            values[WavAudioFormat::bwavOriginationDate] = String::fromUTF8 (originationDate, sizeof (originationDate));
            values[WavAudioFormat::bwavOriginationTime] = String::fromUTF8 (originationTime, sizeof (originationTime));

            auto timeLow  = ByteOrder::swapIfBigEndian (timeRefLow);
            auto timeHigh = ByteOrder::swapIfBigEndian (timeRefHigh);
            auto time = (((int64) timeHigh) << 32) + timeLow;

            values[WavAudioFormat::bwavTimeReference] = String (time);
            values[WavAudioFormat::bwavCodingHistory] = String::fromUTF8 (codingHistory, totalSize - (int) offsetof (BWAVChunk, codingHistory));
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            MemoryBlock data (roundUpSize (sizeof (BWAVChunk) + getValueWithDefault (values, WavAudioFormat::bwavCodingHistory).getNumBytesAsUTF8()));
            data.fillWith (0);

            auto* b = (BWAVChunk*) data.getData();

            // Allow these calls to overwrite an extra byte at the end, which is fine as long
            // as they get called in the right order.
            getValueWithDefault (values, WavAudioFormat::bwavDescription)    .copyToUTF8 (b->description, 257);
            getValueWithDefault (values, WavAudioFormat::bwavOriginator)     .copyToUTF8 (b->originator, 33);
            getValueWithDefault (values, WavAudioFormat::bwavOriginatorRef)  .copyToUTF8 (b->originatorRef, 33);
            getValueWithDefault (values, WavAudioFormat::bwavOriginationDate).copyToUTF8 (b->originationDate, 11);
            getValueWithDefault (values, WavAudioFormat::bwavOriginationTime).copyToUTF8 (b->originationTime, 9);

            auto time = getValueWithDefault (values, WavAudioFormat::bwavTimeReference).getLargeIntValue();
            b->timeRefLow = ByteOrder::swapIfBigEndian ((uint32) (time & 0xffffffff));
            b->timeRefHigh = ByteOrder::swapIfBigEndian ((uint32) (time >> 32));

            getValueWithDefault (values, WavAudioFormat::bwavCodingHistory).copyToUTF8 (b->codingHistory,
                                                                                        data.getSize() - offsetof (BWAVChunk, codingHistory));

            if (b->description[0] != 0
                || b->originator[0] != 0
                || b->originationDate[0] != 0
                || b->originationTime[0] != 0
                || b->codingHistory[0] != 0
                || time != 0)
            {
                return data;
            }

            return {};
        }

    } JUCE_PACKED;

    //==============================================================================
    inline AudioChannelSet canonicalWavChannelSet (int numChannels)
    {
        if (numChannels == 1)  return AudioChannelSet::mono();
        if (numChannels == 2)  return AudioChannelSet::stereo();
        if (numChannels == 3)  return AudioChannelSet::createLCR();
        if (numChannels == 4)  return AudioChannelSet::quadraphonic();
        if (numChannels == 5)  return AudioChannelSet::create5point0();
        if (numChannels == 6)  return AudioChannelSet::create5point1();
        if (numChannels == 7)  return AudioChannelSet::create7point0SDDS();
        if (numChannels == 8)  return AudioChannelSet::create7point1SDDS();

        return AudioChannelSet::discreteChannels (numChannels);
    }

    //==============================================================================
    struct SMPLChunk
    {
        struct SampleLoop
        {
            uint32 identifier;
            uint32 type; // these are different in AIFF and WAV
            uint32 start;
            uint32 end;
            uint32 fraction;
            uint32 playCount;
        } JUCE_PACKED;

        uint32 manufacturer;
        uint32 product;
        uint32 samplePeriod;
        uint32 midiUnityNote;
        uint32 midiPitchFraction;
        uint32 smpteFormat;
        uint32 smpteOffset;
        uint32 numSampleLoops;
        uint32 samplerData;
        SampleLoop loops[1];

        template <typename NameType>
        static void setValue (StringMap& values, NameType name, uint32 val)
        {
            values[name] = String (ByteOrder::swapIfBigEndian (val));
        }

        static void setValue (StringMap& values, int prefix, const char* name, uint32 val)
        {
            setValue (values, "Loop" + String (prefix) + name, val);
        }

        void copyTo (StringMap& values, const int totalSize) const
        {
            setValue (values, "Manufacturer",      manufacturer);
            setValue (values, "Product",           product);
            setValue (values, "SamplePeriod",      samplePeriod);
            setValue (values, "MidiUnityNote",     midiUnityNote);
            setValue (values, "MidiPitchFraction", midiPitchFraction);
            setValue (values, "SmpteFormat",       smpteFormat);
            setValue (values, "SmpteOffset",       smpteOffset);
            setValue (values, "NumSampleLoops",    numSampleLoops);
            setValue (values, "SamplerData",       samplerData);

            for (int i = 0; i < (int) numSampleLoops; ++i)
            {
                if ((uint8*) (loops + (i + 1)) > ((uint8*) this) + totalSize)
                    break;

                setValue (values, i, "Identifier", loops[i].identifier);
                setValue (values, i, "Type",       loops[i].type);
                setValue (values, i, "Start",      loops[i].start);
                setValue (values, i, "End",        loops[i].end);
                setValue (values, i, "Fraction",   loops[i].fraction);
                setValue (values, i, "PlayCount",  loops[i].playCount);
            }
        }

        template <typename NameType>
        static uint32 getValue (const StringMap& values, NameType name, const char* def)
        {
            return ByteOrder::swapIfBigEndian ((uint32) getValueWithDefault (values, name, def).getIntValue());
        }

        static uint32 getValue (const StringMap& values, int prefix, const char* name, const char* def)
        {
            return getValue (values, "Loop" + String (prefix) + name, def);
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            MemoryBlock data;
            auto numLoops = jmin (64, getValueWithDefault (values, "NumSampleLoops", "0").getIntValue());

            data.setSize (roundUpSize (sizeof (SMPLChunk) + (size_t) (jmax (0, numLoops - 1)) * sizeof (SampleLoop)), true);

            auto s = static_cast<SMPLChunk*> (data.getData());

            s->manufacturer      = getValue (values, "Manufacturer", "0");
            s->product           = getValue (values, "Product", "0");
            s->samplePeriod      = getValue (values, "SamplePeriod", "0");
            s->midiUnityNote     = getValue (values, "MidiUnityNote", "60");
            s->midiPitchFraction = getValue (values, "MidiPitchFraction", "0");
            s->smpteFormat       = getValue (values, "SmpteFormat", "0");
            s->smpteOffset       = getValue (values, "SmpteOffset", "0");
            s->numSampleLoops    = ByteOrder::swapIfBigEndian ((uint32) numLoops);
            s->samplerData       = getValue (values, "SamplerData", "0");

            for (int i = 0; i < numLoops; ++i)
            {
                auto& loop = s->loops[i];
                loop.identifier = getValue (values, i, "Identifier", "0");
                loop.type       = getValue (values, i, "Type", "0");
                loop.start      = getValue (values, i, "Start", "0");
                loop.end        = getValue (values, i, "End", "0");
                loop.fraction   = getValue (values, i, "Fraction", "0");
                loop.playCount  = getValue (values, i, "PlayCount", "0");
            }

            return data;
        }
    } JUCE_PACKED;

    //==============================================================================
    struct InstChunk
    {
        int8 baseNote;
        int8 detune;
        int8 gain;
        int8 lowNote;
        int8 highNote;
        int8 lowVelocity;
        int8 highVelocity;

        static void setValue (StringMap& values, const char* name, int val)
        {
            values[name] = String (val);
        }

        void copyTo (StringMap& values) const
        {
            setValue (values, "MidiUnityNote",  baseNote);
            setValue (values, "Detune",         detune);
            setValue (values, "Gain",           gain);
            setValue (values, "LowNote",        lowNote);
            setValue (values, "HighNote",       highNote);
            setValue (values, "LowVelocity",    lowVelocity);
            setValue (values, "HighVelocity",   highVelocity);
        }

        static int8 getValue (const StringMap& values, const char* name, const char* def)
        {
            return (int8) getValueWithDefault (values, name, def).getIntValue();
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            MemoryBlock data;

            if (   values.find ("LowNote")  != values.cend()
                && values.find ("HighNote") != values.cend())
            {
                data.setSize (8, true);
                auto* inst = static_cast<InstChunk*> (data.getData());

                inst->baseNote      = getValue (values, "MidiUnityNote", "60");
                inst->detune        = getValue (values, "Detune", "0");
                inst->gain          = getValue (values, "Gain", "0");
                inst->lowNote       = getValue (values, "LowNote", "0");
                inst->highNote      = getValue (values, "HighNote", "127");
                inst->lowVelocity   = getValue (values, "LowVelocity", "1");
                inst->highVelocity  = getValue (values, "HighVelocity", "127");
            }

            return data;
        }
    } JUCE_PACKED;

    //==============================================================================
    struct CueChunk
    {
        struct Cue
        {
            uint32 identifier;
            uint32 order;
            uint32 chunkID;
            uint32 chunkStart;
            uint32 blockStart;
            uint32 offset;
        } JUCE_PACKED;

        uint32 numCues;
        Cue cues[1];

        static void setValue (StringMap& values, int prefix, const char* name, uint32 val)
        {
            values["Cue" + String (prefix) + name] = String (ByteOrder::swapIfBigEndian (val));
        }

        void copyTo (StringMap& values, const int totalSize) const
        {
            values["NumCuePoints"] = String (ByteOrder::swapIfBigEndian (numCues));

            for (int i = 0; i < (int) numCues; ++i)
            {
                if ((uint8*) (cues + (i + 1)) > ((uint8*) this) + totalSize)
                    break;

                setValue (values, i, "Identifier",  cues[i].identifier);
                setValue (values, i, "Order",       cues[i].order);
                setValue (values, i, "ChunkID",     cues[i].chunkID);
                setValue (values, i, "ChunkStart",  cues[i].chunkStart);
                setValue (values, i, "BlockStart",  cues[i].blockStart);
                setValue (values, i, "Offset",      cues[i].offset);
            }
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            MemoryBlock data;
            const int numCues = getValueWithDefault (values, "NumCuePoints", "0").getIntValue();

            if (numCues > 0)
            {
                data.setSize (roundUpSize (sizeof (CueChunk) + (size_t) (numCues - 1) * sizeof (Cue)), true);

                auto c = static_cast<CueChunk*> (data.getData());

                c->numCues = ByteOrder::swapIfBigEndian ((uint32) numCues);

                const String dataChunkID (chunkName ("data"));
                int nextOrder = 0;

               #if JUCE_DEBUG
                Array<uint32> identifiers;
               #endif

                for (int i = 0; i < numCues; ++i)
                {
                    auto prefix = "Cue" + String (i);
                    auto identifier = (uint32) getValueWithDefault (values, prefix + "Identifier", "0").getIntValue();

                   #if JUCE_DEBUG
                    jassert (! identifiers.contains (identifier));
                    identifiers.add (identifier);
                   #endif

                    auto order = getValueWithDefault (values, prefix + "Order", String (nextOrder)).getIntValue();
                    nextOrder = jmax (nextOrder, order) + 1;

                    auto& cue = c->cues[i];
                    cue.identifier   = ByteOrder::swapIfBigEndian ((uint32) identifier);
                    cue.order        = ByteOrder::swapIfBigEndian ((uint32) order);
                    cue.chunkID      = ByteOrder::swapIfBigEndian ((uint32) getValueWithDefault (values, prefix + "ChunkID", dataChunkID).getIntValue());
                    cue.chunkStart   = ByteOrder::swapIfBigEndian ((uint32) getValueWithDefault (values, prefix + "ChunkStart", "0").getIntValue());
                    cue.blockStart   = ByteOrder::swapIfBigEndian ((uint32) getValueWithDefault (values, prefix + "BlockStart", "0").getIntValue());
                    cue.offset       = ByteOrder::swapIfBigEndian ((uint32) getValueWithDefault (values, prefix + "Offset", "0").getIntValue());
                }
            }

            return data;
        }

    } JUCE_PACKED;

    //==============================================================================
    namespace ListChunk
    {
        static int getValue (const StringMap& values, const String& name)
        {
            return getValueWithDefault (values, name, "0").getIntValue();
        }

        static int getValue (const StringMap& values, const String& prefix, const char* name)
        {
            return getValue (values, prefix + name);
        }

        static void appendLabelOrNoteChunk (const StringMap& values, const String& prefix,
                                            const int chunkType, MemoryOutputStream& out)
        {
            auto label = getValueWithDefault (values, prefix + "Text", prefix);
            auto labelLength = (int) label.getNumBytesAsUTF8() + 1;
            auto chunkLength = 4 + labelLength + (labelLength & 1);

            out.writeInt (chunkType);
            out.writeInt (chunkLength);
            out.writeInt (getValue (values, prefix, "Identifier"));
            out.write (label.toUTF8(), (size_t) labelLength);

            if ((out.getDataSize() & 1) != 0)
                out.writeByte (0);
        }

        static void appendExtraChunk (const StringMap& values, const String& prefix, MemoryOutputStream& out)
        {
            auto text = getValueWithDefault (values, prefix + "Text", prefix);

            auto textLength = (int) text.getNumBytesAsUTF8() + 1; // include null terminator
            auto chunkLength = textLength + 20 + (textLength & 1);

            out.writeInt (chunkName ("ltxt"));
            out.writeInt (chunkLength);
            out.writeInt (getValue (values, prefix, "Identifier"));
            out.writeInt (getValue (values, prefix, "SampleLength"));
            out.writeInt (getValue (values, prefix, "Purpose"));
            out.writeShort ((short) getValue (values, prefix, "Country"));
            out.writeShort ((short) getValue (values, prefix, "Language"));
            out.writeShort ((short) getValue (values, prefix, "Dialect"));
            out.writeShort ((short) getValue (values, prefix, "CodePage"));
            out.write (text.toUTF8(), (size_t) textLength);

            if ((out.getDataSize() & 1) != 0)
                out.writeByte (0);
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            auto numCueLabels  = getValue (values, "NumCueLabels");
            auto numCueNotes   = getValue (values, "NumCueNotes");
            auto numCueRegions = getValue (values, "NumCueRegions");

            MemoryOutputStream out;

            if (numCueLabels + numCueNotes + numCueRegions > 0)
            {
                out.writeInt (chunkName ("adtl"));

                for (int i = 0; i < numCueLabels; ++i)
                    appendLabelOrNoteChunk (values, "CueLabel" + String (i), chunkName ("labl"), out);

                for (int i = 0; i < numCueNotes; ++i)
                    appendLabelOrNoteChunk (values, "CueNote" + String (i), chunkName ("note"), out);

                for (int i = 0; i < numCueRegions; ++i)
                    appendExtraChunk (values, "CueRegion" + String (i), out);
            }

            return out.getMemoryBlock();
        }
    }

    //==============================================================================
    /** Reads a RIFF List Info chunk from a stream positioned just after the size byte. */
    namespace ListInfoChunk
    {
        static const char* const types[] =
        {
            WavAudioFormat::riffInfoArchivalLocation,
            WavAudioFormat::riffInfoArtist,
            WavAudioFormat::riffInfoBaseURL,
            WavAudioFormat::riffInfoCinematographer,
            WavAudioFormat::riffInfoComment,
            WavAudioFormat::riffInfoComments,
            WavAudioFormat::riffInfoComment2,
            WavAudioFormat::riffInfoCommissioned,
            WavAudioFormat::riffInfoCopyright,
            WavAudioFormat::riffInfoCostumeDesigner,
            WavAudioFormat::riffInfoCountry,
            WavAudioFormat::riffInfoCropped,
            WavAudioFormat::riffInfoDateCreated,
            WavAudioFormat::riffInfoDateTimeOriginal,
            WavAudioFormat::riffInfoDefaultAudioStream,
            WavAudioFormat::riffInfoDimension,
            WavAudioFormat::riffInfoDirectory,
            WavAudioFormat::riffInfoDistributedBy,
            WavAudioFormat::riffInfoDotsPerInch,
            WavAudioFormat::riffInfoEditedBy,
            WavAudioFormat::riffInfoEighthLanguage,
            WavAudioFormat::riffInfoEncodedBy,
            WavAudioFormat::riffInfoEndTimecode,
            WavAudioFormat::riffInfoEngineer,
            WavAudioFormat::riffInfoFifthLanguage,
            WavAudioFormat::riffInfoFirstLanguage,
            WavAudioFormat::riffInfoFourthLanguage,
            WavAudioFormat::riffInfoGenre,
            "IGNR",
            WavAudioFormat::riffInfoKeywords,
            WavAudioFormat::riffInfoLanguage,
            WavAudioFormat::riffInfoLength,
            WavAudioFormat::riffInfoLightness,
            WavAudioFormat::riffInfoLocation,
            WavAudioFormat::riffInfoLogoIconURL,
            WavAudioFormat::riffInfoLogoURL,
            WavAudioFormat::riffInfoMedium,
            WavAudioFormat::riffInfoMoreInfoBannerImage,
            WavAudioFormat::riffInfoMoreInfoBannerURL,
            WavAudioFormat::riffInfoMoreInfoText,
            WavAudioFormat::riffInfoMoreInfoURL,
            WavAudioFormat::riffInfoMusicBy,
            WavAudioFormat::riffInfoNinthLanguage,
            WavAudioFormat::riffInfoNumberOfParts,
            WavAudioFormat::riffInfoOrganisation,
            WavAudioFormat::riffInfoPart,
            WavAudioFormat::riffInfoProducedBy,
            WavAudioFormat::riffInfoProductName,
            WavAudioFormat::riffInfoProductionDesigner,
            WavAudioFormat::riffInfoProductionStudio,
            WavAudioFormat::riffInfoRate,
            WavAudioFormat::riffInfoRated,
            WavAudioFormat::riffInfoRating,
            WavAudioFormat::riffInfoRippedBy,
            WavAudioFormat::riffInfoSecondaryGenre,
            WavAudioFormat::riffInfoSecondLanguage,
            WavAudioFormat::riffInfoSeventhLanguage,
            WavAudioFormat::riffInfoSharpness,
            WavAudioFormat::riffInfoSixthLanguage,
            WavAudioFormat::riffInfoSoftware,
            WavAudioFormat::riffInfoSoundSchemeTitle,
            WavAudioFormat::riffInfoSource,
            WavAudioFormat::riffInfoSourceFrom,
            WavAudioFormat::riffInfoStarring_ISTR,
            WavAudioFormat::riffInfoStarring_STAR,
            WavAudioFormat::riffInfoStartTimecode,
            WavAudioFormat::riffInfoStatistics,
            WavAudioFormat::riffInfoSubject,
            WavAudioFormat::riffInfoTapeName,
            WavAudioFormat::riffInfoTechnician,
            WavAudioFormat::riffInfoThirdLanguage,
            WavAudioFormat::riffInfoTimeCode,
            WavAudioFormat::riffInfoTitle,
            WavAudioFormat::riffInfoTrackNo,
            WavAudioFormat::riffInfoTrackNumber,
            WavAudioFormat::riffInfoURL,
            WavAudioFormat::riffInfoVegasVersionMajor,
            WavAudioFormat::riffInfoVegasVersionMinor,
            WavAudioFormat::riffInfoVersion,
            WavAudioFormat::riffInfoWatermarkURL,
            WavAudioFormat::riffInfoWrittenBy,
            WavAudioFormat::riffInfoYear
        };

        static bool isMatchingTypeIgnoringCase (const int value, const char* const name) noexcept
        {
            for (int i = 0; i < 4; ++i)
                if ((juce_wchar) name[i] != CharacterFunctions::toUpperCase ((juce_wchar) ((value >> (i * 8)) & 0xff)))
                    return false;

            return true;
        }

        static void addToMetadata (StringMap& values, InputStream& input, int64 chunkEnd)
        {
            while (input.getPosition() < chunkEnd)
            {
                auto infoType = input.readInt();
                auto infoLength = chunkEnd - input.getPosition();

                if (infoLength > 0)
                {
                    infoLength = jmin (infoLength, (int64) input.readInt());

                    if (infoLength <= 0)
                        return;

                    for (auto& type : types)
                    {
                        if (isMatchingTypeIgnoringCase (infoType, type))
                        {
                            MemoryBlock mb;
                            input.readIntoMemoryBlock (mb, (ssize_t) infoLength);

                            if (infoLength & 1)
                                input.skipNextBytes (1);

                            values[type] = String::createStringFromData ((const char*) mb.getData(),
                                                                         (int) mb.getSize());
                            break;
                        }
                    }
                }
            }
        }

        static bool writeValue (const StringMap& values, MemoryOutputStream& out, const char* paramName)
        {
            auto value = getValueWithDefault (values, paramName, {});

            if (value.isEmpty())
                return false;

            auto valueLength = (int) value.getNumBytesAsUTF8() + 1;
            auto chunkLength = valueLength + (valueLength & 1);

            out.writeInt (chunkName (paramName));
            out.writeInt (chunkLength);
            out.write (value.toUTF8(), (size_t) valueLength);

            if ((out.getDataSize() & 1) != 0)
                out.writeByte (0);

            return true;
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            MemoryOutputStream out;
            out.writeInt (chunkName ("INFO"));
            bool anyParamsDefined = false;

            for (auto& type : types)
                if (writeValue (values, out, type))
                    anyParamsDefined = true;

            return anyParamsDefined ? out.getMemoryBlock() : MemoryBlock();
        }
    }

    //==============================================================================
    struct AcidChunk
    {
        /** Reads an acid RIFF chunk from a stream positioned just after the size byte. */
        AcidChunk (InputStream& input, size_t length)
        {
            zerostruct (*this);
            input.read (this, (int) jmin (sizeof (*this), length));
        }

        AcidChunk (const StringMap& values)
        {
            zerostruct (*this);

            flags = getFlagIfPresent (values, WavAudioFormat::acidOneShot,   0x01)
                  | getFlagIfPresent (values, WavAudioFormat::acidRootSet,   0x02)
                  | getFlagIfPresent (values, WavAudioFormat::acidStretch,   0x04)
                  | getFlagIfPresent (values, WavAudioFormat::acidDiskBased, 0x08)
                  | getFlagIfPresent (values, WavAudioFormat::acidizerFlag,  0x10);

            if (getValueWithDefault (values, WavAudioFormat::acidRootSet).getIntValue() != 0)
                rootNote = ByteOrder::swapIfBigEndian ((uint16) getValueWithDefault (values, WavAudioFormat::acidRootNote).getIntValue());

            numBeats          = ByteOrder::swapIfBigEndian ((uint32) getValueWithDefault (values, WavAudioFormat::acidBeats).getIntValue());
            meterDenominator  = ByteOrder::swapIfBigEndian ((uint16) getValueWithDefault (values, WavAudioFormat::acidDenominator).getIntValue());
            meterNumerator    = ByteOrder::swapIfBigEndian ((uint16) getValueWithDefault (values, WavAudioFormat::acidNumerator).getIntValue());

            const auto iter = values.find (WavAudioFormat::acidTempo);

            if (iter != values.cend())
                tempo = swapFloatByteOrder (iter->second.getFloatValue());
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            return AcidChunk (values).toMemoryBlock();
        }

        MemoryBlock toMemoryBlock() const
        {
            return (flags != 0 || rootNote != 0 || numBeats != 0 || meterDenominator != 0 || meterNumerator != 0)
                      ? MemoryBlock (this, sizeof (*this)) : MemoryBlock();
        }

        void addToMetadata (StringMap& values) const
        {
            setBoolFlag (values, WavAudioFormat::acidOneShot,   0x01);
            setBoolFlag (values, WavAudioFormat::acidRootSet,   0x02);
            setBoolFlag (values, WavAudioFormat::acidStretch,   0x04);
            setBoolFlag (values, WavAudioFormat::acidDiskBased, 0x08);
            setBoolFlag (values, WavAudioFormat::acidizerFlag,  0x10);

            if (flags & 0x02) // root note set
                values[WavAudioFormat::acidRootNote] = String (ByteOrder::swapIfBigEndian (rootNote));

            values[WavAudioFormat::acidBeats]       = String (ByteOrder::swapIfBigEndian (numBeats));
            values[WavAudioFormat::acidDenominator] = String (ByteOrder::swapIfBigEndian (meterDenominator));
            values[WavAudioFormat::acidNumerator]   = String (ByteOrder::swapIfBigEndian (meterNumerator));
            values[WavAudioFormat::acidTempo]       = String (swapFloatByteOrder (tempo));
        }

        void setBoolFlag (StringMap& values, const char* name, uint32 mask) const
        {
            values[name] = (flags & ByteOrder::swapIfBigEndian (mask)) ? "1" : "0";
        }

        static uint32 getFlagIfPresent (const StringMap& values, const char* name, uint32 flag)
        {
            return getValueWithDefault (values, name).getIntValue() != 0 ? ByteOrder::swapIfBigEndian (flag) : 0;
        }

        static float swapFloatByteOrder (const float x) noexcept
        {
           #ifdef JUCE_BIG_ENDIAN
            union { uint32 asInt; float asFloat; } n;
            n.asFloat = x;
            n.asInt = ByteOrder::swap (n.asInt);
            return n.asFloat;
           #else
            return x;
           #endif
        }

        uint32 flags;
        uint16 rootNote;
        uint16 reserved1;
        float reserved2;
        uint32 numBeats;
        uint16 meterDenominator;
        uint16 meterNumerator;
        float tempo;

    } JUCE_PACKED;

    //==============================================================================
    struct TracktionChunk
    {
        static MemoryBlock createFrom (const StringMap& values)
        {
            MemoryOutputStream out;
            auto s = getValueWithDefault (values, WavAudioFormat::tracktionLoopInfo);

            if (s.isNotEmpty())
            {
                out.writeString (s);

                if ((out.getDataSize() & 1) != 0)
                    out.writeByte (0);
            }

            return out.getMemoryBlock();
        }
    };

    //==============================================================================
    namespace IXMLChunk
    {
        static const std::unordered_set<String> aswgMetadataKeys
        {
            WavAudioFormat::aswgContentType,
            WavAudioFormat::aswgProject,
            WavAudioFormat::aswgOriginator,
            WavAudioFormat::aswgOriginatorStudio,
            WavAudioFormat::aswgNotes,
            WavAudioFormat::aswgSession,
            WavAudioFormat::aswgState,
            WavAudioFormat::aswgEditor,
            WavAudioFormat::aswgMixer,
            WavAudioFormat::aswgFxChainName,
            WavAudioFormat::aswgChannelConfig,
            WavAudioFormat::aswgAmbisonicFormat,
            WavAudioFormat::aswgAmbisonicChnOrder,
            WavAudioFormat::aswgAmbisonicNorm,
            WavAudioFormat::aswgMicType,
            WavAudioFormat::aswgMicConfig,
            WavAudioFormat::aswgMicDistance,
            WavAudioFormat::aswgRecordingLoc,
            WavAudioFormat::aswgIsDesigned,
            WavAudioFormat::aswgRecEngineer,
            WavAudioFormat::aswgRecStudio,
            WavAudioFormat::aswgImpulseLocation,
            WavAudioFormat::aswgCategory,
            WavAudioFormat::aswgSubCategory,
            WavAudioFormat::aswgCatId,
            WavAudioFormat::aswgUserCategory,
            WavAudioFormat::aswgUserData,
            WavAudioFormat::aswgVendorCategory,
            WavAudioFormat::aswgFxName,
            WavAudioFormat::aswgLibrary,
            WavAudioFormat::aswgCreatorId,
            WavAudioFormat::aswgSourceId,
            WavAudioFormat::aswgRmsPower,
            WavAudioFormat::aswgLoudness,
            WavAudioFormat::aswgLoudnessRange,
            WavAudioFormat::aswgMaxPeak,
            WavAudioFormat::aswgSpecDensity,
            WavAudioFormat::aswgZeroCrossRate,
            WavAudioFormat::aswgPapr,
            WavAudioFormat::aswgText,
            WavAudioFormat::aswgEfforts,
            WavAudioFormat::aswgEffortType,
            WavAudioFormat::aswgProjection,
            WavAudioFormat::aswgLanguage,
            WavAudioFormat::aswgTimingRestriction,
            WavAudioFormat::aswgCharacterName,
            WavAudioFormat::aswgCharacterGender,
            WavAudioFormat::aswgCharacterAge,
            WavAudioFormat::aswgCharacterRole,
            WavAudioFormat::aswgActorName,
            WavAudioFormat::aswgActorGender,
            WavAudioFormat::aswgDirector,
            WavAudioFormat::aswgDirection,
            WavAudioFormat::aswgFxUsed,
            WavAudioFormat::aswgUsageRights,
            WavAudioFormat::aswgIsUnion,
            WavAudioFormat::aswgAccent,
            WavAudioFormat::aswgEmotion,
            WavAudioFormat::aswgComposor,
            WavAudioFormat::aswgArtist,
            WavAudioFormat::aswgSongTitle,
            WavAudioFormat::aswgGenre,
            WavAudioFormat::aswgSubGenre,
            WavAudioFormat::aswgProducer,
            WavAudioFormat::aswgMusicSup,
            WavAudioFormat::aswgInstrument,
            WavAudioFormat::aswgMusicPublisher,
            WavAudioFormat::aswgRightsOwner,
            WavAudioFormat::aswgIsSource,
            WavAudioFormat::aswgIsLoop,
            WavAudioFormat::aswgIntensity,
            WavAudioFormat::aswgIsFinal,
            WavAudioFormat::aswgOrderRef,
            WavAudioFormat::aswgIsOst,
            WavAudioFormat::aswgIsCinematic,
            WavAudioFormat::aswgIsLicensed,
            WavAudioFormat::aswgIsDiegetic,
            WavAudioFormat::aswgMusicVersion,
            WavAudioFormat::aswgIsrcId,
            WavAudioFormat::aswgTempo,
            WavAudioFormat::aswgTimeSig,
            WavAudioFormat::aswgInKey,
            WavAudioFormat::aswgBillingCode
        };

        static void addToMetadata (StringMap& destValues, const String& source)
        {
            if (auto xml = parseXML (source))
            {
                if (xml->hasTagName ("BWFXML"))
                {
                    if (const auto* entry = xml->getChildByName (WavAudioFormat::aswgVersion))
                        destValues[WavAudioFormat::aswgVersion] = entry->getAllSubText();

                    if (const auto* aswgElement = xml->getChildByName ("ASWG"))
                    {
                        for (const auto* entry : aswgElement->getChildIterator())
                        {
                            const auto& tag = entry->getTagName();

                            if (aswgMetadataKeys.find (tag) != aswgMetadataKeys.end())
                                destValues[tag] = entry->getAllSubText();
                        }
                    }
                }
            }
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            auto createTextElement = [] (const StringRef& key, const StringRef& value)
            {
                auto* elem = new XmlElement (key);
                elem->addTextElement (value);
                return elem;
            };

            std::unique_ptr<XmlElement> aswgElement;

            for (const auto& pair : values)
            {
                if (aswgMetadataKeys.find (pair.first) != aswgMetadataKeys.end())
                {
                    if (aswgElement == nullptr)
                        aswgElement = std::make_unique<XmlElement> ("ASWG");

                    aswgElement->addChildElement (createTextElement (pair.first, pair.second));
                }
            }

            MemoryOutputStream outputStream;

            if (aswgElement != nullptr)
            {
                XmlElement xml ("BWFXML");
                auto aswgVersion = getValueWithDefault (values, WavAudioFormat::aswgVersion, "3.01");
                xml.addChildElement (createTextElement (WavAudioFormat::aswgVersion, aswgVersion));
                xml.addChildElement (aswgElement.release());
                xml.writeTo (outputStream);
                outputStream.writeRepeatedByte (0, outputStream.getDataSize());
            }

            return outputStream.getMemoryBlock();
        }
    }

    //==============================================================================
    namespace AXMLChunk
    {
        static void addToMetadata (StringMap& destValues, const String& source)
        {
            if (auto xml = parseXML (source))
            {
                if (xml->hasTagName ("ebucore:ebuCoreMain"))
                {
                    if (auto xml2 = xml->getChildByName ("ebucore:coreMetadata"))
                    {
                        if (auto xml3 = xml2->getChildByName ("ebucore:identifier"))
                        {
                            if (auto xml4 = xml3->getChildByName ("dc:identifier"))
                            {
                                auto ISRCCode = xml4->getAllSubText().fromFirstOccurrenceOf ("ISRC:", false, true);

                                if (ISRCCode.isNotEmpty())
                                {
                                    // We set ISRC here for backwards compatibility.
                                    // If the INFO 'source' field is set in the info chunk, then the
                                    // value for this key will be overwritten later.
                                    destValues[WavAudioFormat::riffInfoSource] = destValues[WavAudioFormat::internationalStandardRecordingCode] = ISRCCode;
                                }
                            }
                        }
                    }
                }
            }
        }

        static MemoryBlock createFrom (const StringMap& values)
        {
            // Use the new ISRC key if it is present, but fall back to the
            // INFO 'source' value for backwards compatibility.
            auto ISRC = getValueWithDefault (values,
                                             WavAudioFormat::internationalStandardRecordingCode,
                                             getValueWithDefault (values, WavAudioFormat::riffInfoSource));

            MemoryOutputStream xml;

            if (ISRC.isNotEmpty())
            {
                // If you are trying to set the ISRC, make sure that you are using
                // WavAudioFormat::internationalStandardRecordingCode as the metadata key,
                // and that the value is 12 characters long. If you are trying to set the
                // 'source' field in the INFO chunk, set the
                // WavAudioFormat::internationalStandardRecordingCode metadata field to the
                // empty string to silence this assertion.
                jassert (ISRC.length() == 12);

                xml << "<ebucore:ebuCoreMain xmlns:dc=\" http://purl.org/dc/elements/1.1/\" "
                                            "xmlns:ebucore=\"urn:ebu:metadata-schema:ebuCore_2012\">"
                         "<ebucore:coreMetadata>"
                           "<ebucore:identifier typeLabel=\"GUID\" "
                                               "typeDefinition=\"Globally Unique Identifier\" "
                                               "formatLabel=\"ISRC\" "
                                               "formatDefinition=\"International Standard Recording Code\" "
                                               "formatLink=\"http://www.ebu.ch/metadata/cs/ebu_IdentifierTypeCodeCS.xml#3.7\">"
                             "<dc:identifier>ISRC:" << ISRC << "</dc:identifier>"
                           "</ebucore:identifier>"
                         "</ebucore:coreMetadata>"
                       "</ebucore:ebuCoreMain>";

                xml.writeRepeatedByte (0, xml.getDataSize());  // ensures even size, null termination and room for future growing
            }

            return xml.getMemoryBlock();
        }
    }

    //==============================================================================
    struct ExtensibleWavSubFormat
    {
        uint32 data1;
        uint16 data2;
        uint16 data3;
        uint8  data4[8];

        bool operator== (const ExtensibleWavSubFormat& other) const noexcept   { return memcmp (this, &other, sizeof (*this)) == 0; }
        bool operator!= (const ExtensibleWavSubFormat& other) const noexcept   { return ! operator== (other); }

    } JUCE_PACKED;

    static const ExtensibleWavSubFormat pcmFormat       = { 0x00000001, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
    static const ExtensibleWavSubFormat IEEEFloatFormat = { 0x00000003, 0x0000, 0x0010, { 0x80, 0x00, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };
    static const ExtensibleWavSubFormat ambisonicFormat = { 0x00000001, 0x0721, 0x11d3, { 0x86, 0x44, 0xC8, 0xC1, 0xCA, 0x00, 0x00, 0x00 } };

    struct DataSize64Chunk   // chunk ID = 'ds64' if data size > 0xffffffff, 'JUNK' otherwise
    {
        uint32 riffSizeLow;     // low 4 byte size of RF64 block
        uint32 riffSizeHigh;    // high 4 byte size of RF64 block
        uint32 dataSizeLow;     // low 4 byte size of data chunk
        uint32 dataSizeHigh;    // high 4 byte size of data chunk
        uint32 sampleCountLow;  // low 4 byte sample count of fact chunk
        uint32 sampleCountHigh; // high 4 byte sample count of fact chunk
        uint32 tableLength;     // number of valid entries in array 'table'
    } JUCE_PACKED;

    #if JUCE_MSVC
     #pragma pack (pop)
    #endif
}

//==============================================================================
class WavAudioFormatReader final : public AudioFormatReader
{
public:
    WavAudioFormatReader (InputStream* in)  : AudioFormatReader (in, wavFormatName)
    {
        using namespace WavFileHelpers;
        uint64 len = 0, end = 0;
        int cueNoteIndex = 0;
        int cueLabelIndex = 0;
        int cueRegionIndex = 0;

        StringMap dict;

        auto streamStartPos = input->getPosition();
        auto firstChunkType = input->readInt();

        if (firstChunkType == chunkName ("RF64"))
        {
            input->skipNextBytes (4); // size is -1 for RF64
            isRF64 = true;
        }
        else if (firstChunkType == chunkName ("RIFF"))
        {
            len = (uint64) (uint32) input->readInt();
            end = len + (uint64) input->getPosition();
        }
        else
        {
            return;
        }

        auto startOfRIFFChunk = input->getPosition();

        if (input->readInt() == chunkName ("WAVE"))
        {
            if (isRF64 && input->readInt() == chunkName ("ds64"))
            {
                auto length = (uint32) input->readInt();

                if (length < 28)
                    return;

                auto chunkEnd = input->getPosition() + length + (length & 1);
                len = (uint64) input->readInt64();
                end = len + (uint64) startOfRIFFChunk;
                dataLength = input->readInt64();
                input->setPosition (chunkEnd);
            }

            while ((uint64) input->getPosition() < end && ! input->isExhausted())
            {
                auto chunkType = input->readInt();
                auto length = (uint32) input->readInt();
                const auto numBytesAvailable = input->getNumBytesRemaining();

                auto chunkEnd = input->getPosition() + length + (length & 1);

                if (numBytesAvailable >= 0)
                {
                    if ((int64) length > numBytesAvailable)
                        return;

                    // We allow the byte padding at the end of the file to be missing as long as
                    // the chunk length is not greater than the number of bytes available. Programs
                    // generally seem to parse such malformed wav files.
                    chunkEnd = jmin (chunkEnd, input->getPosition() + numBytesAvailable);
                }

                if (chunkType == chunkName ("fmt "))
                {
                    // read the format chunk
                    auto format = (unsigned short) input->readShort();
                    numChannels = (uint16) input->readShort();
                    const auto intSampleRate = (uint32_t) input->readInt();
                    sampleRate = intSampleRate;
                    auto bytesPerSec = (uint32_t) input->readInt();
                    input->skipNextBytes (2);
                    bitsPerSample = (uint16) input->readShort();

                    if (bitsPerSample > 64 && intSampleRate > 0)
                    {
                        bytesPerFrame = (int) (bytesPerSec / intSampleRate);
                        jassert (bytesPerFrame >= 0);

                        if (numChannels > 0)
                            bitsPerSample = 8 * (unsigned int) bytesPerFrame / numChannels;
                    }
                    else
                    {
                        bytesPerFrame = (int) (numChannels * bitsPerSample / 8);
                    }

                    if (format == 3)
                    {
                        usesFloatingPointData = true;
                    }
                    else if (format == 0xfffe) // WAVE_FORMAT_EXTENSIBLE
                    {
                        if (length < 40) // too short
                        {
                            bytesPerFrame = 0;
                        }
                        else
                        {
                            input->skipNextBytes (4); // skip over size and bitsPerSample
                            auto channelMask = input->readInt();
                            dict["ChannelMask"] = String (channelMask);
                            channelLayout = getChannelLayoutFromMask (channelMask, numChannels);

                            ExtensibleWavSubFormat subFormat;
                            subFormat.data1 = (uint32) input->readInt();
                            subFormat.data2 = (uint16) input->readShort();
                            subFormat.data3 = (uint16) input->readShort();
                            input->read (subFormat.data4, sizeof (subFormat.data4));

                            if (subFormat == IEEEFloatFormat)
                                usesFloatingPointData = true;
                            else if (subFormat != pcmFormat && subFormat != ambisonicFormat)
                                bytesPerFrame = 0;
                        }
                    }
                    else if (format == 0x674f  // WAVE_FORMAT_OGG_VORBIS_MODE_1
                          || format == 0x6750  // WAVE_FORMAT_OGG_VORBIS_MODE_2
                          || format == 0x6751  // WAVE_FORMAT_OGG_VORBIS_MODE_3
                          || format == 0x676f  // WAVE_FORMAT_OGG_VORBIS_MODE_1_PLUS
                          || format == 0x6770  // WAVE_FORMAT_OGG_VORBIS_MODE_2_PLUS
                          || format == 0x6771) // WAVE_FORMAT_OGG_VORBIS_MODE_3_PLUS
                    {
                        isSubformatOggVorbis = true;
                        sampleRate = 0; // to mark the wav reader as failed
                        input->setPosition (streamStartPos);
                        return;
                    }
                    else if (format != 1)
                    {
                        bytesPerFrame = 0;
                    }
                }
                else if (chunkType == chunkName ("data"))
                {
                    if (isRF64)
                    {
                        if (dataLength > 0)
                            chunkEnd = input->getPosition() + dataLength + (dataLength & 1);
                    }
                    else
                    {
                        dataLength = length;
                    }

                    dataChunkStart = input->getPosition();
                    lengthInSamples = (bytesPerFrame > 0) ? (dataLength / bytesPerFrame) : 0;
                }
                else if (length <= maxMetadataChunkSize)
                {
                    if (chunkType == chunkName ("bext"))
                    {
                        bwavChunkStart = input->getPosition();
                        bwavSize = length;

                        HeapBlock<BWAVChunk> bwav;
                        bwav.calloc (jmax ((size_t) length + 1, sizeof (BWAVChunk)), 1);

                        if (bwav.getData() == nullptr)
                            break;

                        input->read (bwav, (int) length);
                        bwav->copyTo (dict, (int) length);
                    }
                    else if (chunkType == chunkName ("smpl"))
                    {
                        HeapBlock<SMPLChunk> smpl;
                        smpl.calloc (jmax ((size_t) length + 1, sizeof (SMPLChunk)), 1);

                        if (smpl.getData() == nullptr)
                            break;

                        input->read (smpl, (int) length);
                        smpl->copyTo (dict, (int) length);
                    }
                    else if (chunkType == chunkName ("inst") || chunkType == chunkName ("INST")) // need to check which...
                    {
                        HeapBlock<InstChunk> inst;
                        inst.calloc (jmax ((size_t) length + 1, sizeof (InstChunk)), 1);

                        if (inst.getData() == nullptr)
                            break;

                        input->read (inst, (int) length);
                        inst->copyTo (dict);
                    }
                    else if (chunkType == chunkName ("cue "))
                    {
                        HeapBlock<CueChunk> cue;
                        cue.calloc (jmax ((size_t) length + 1, sizeof (CueChunk)), 1);

                        if (cue.getData() == nullptr)
                            break;

                        input->read (cue, (int) length);
                        cue->copyTo (dict, (int) length);
                    }
                    else if (chunkType == chunkName ("axml"))
                    {
                        MemoryBlock axml;
                        input->readIntoMemoryBlock (axml, (ssize_t) length);
                        AXMLChunk::addToMetadata (dict, axml.toString());
                    }
                    else if (chunkType == chunkName ("iXML"))
                    {
                        MemoryBlock ixml;
                        input->readIntoMemoryBlock (ixml, (ssize_t) length);
                        IXMLChunk::addToMetadata (dict, ixml.toString());
                    }
                    else if (chunkType == chunkName ("LIST"))
                    {
                        auto subChunkType = input->readInt();

                        if (subChunkType == chunkName ("info") || subChunkType == chunkName ("INFO"))
                        {
                            ListInfoChunk::addToMetadata (dict, *input, chunkEnd);
                        }
                        else if (subChunkType == chunkName ("adtl"))
                        {
                            constexpr uint32 labelHeaderSize = 4;    // the cue identifier
                            constexpr uint32 regionHeaderSize = 20;  // the cue identifier and the region fields

                            while (input->getPosition() < chunkEnd && ! input->isExhausted())
                            {
                                auto adtlChunkType = input->readInt();
                                auto adtlLength = (uint32) input->readInt();

                                // A sub-chunk can't extend beyond the end of the enclosing LIST chunk
                                if (chunkEnd - input->getPosition() < (int64) adtlLength)
                                    break;

                                auto adtlChunkEnd = input->getPosition() + (adtlLength + (adtlLength & 1));

                                if ((adtlChunkType == chunkName ("labl") || adtlChunkType == chunkName ("note"))
                                    && labelHeaderSize <= adtlLength)
                                {
                                    String prefix;

                                    if (adtlChunkType == chunkName ("labl"))
                                        prefix << "CueLabel" << cueLabelIndex++;
                                    else if (adtlChunkType == chunkName ("note"))
                                        prefix << "CueNote" << cueNoteIndex++;

                                    auto identifier = (uint32) input->readInt();
                                    auto stringLength = (int) (adtlLength - labelHeaderSize);

                                    MemoryBlock textBlock;
                                    input->readIntoMemoryBlock (textBlock, stringLength);

                                    dict[prefix + "Identifier"] = String (identifier);
                                    dict[prefix + "Text"] = textBlock.toString();
                                }
                                else if (adtlChunkType == chunkName ("ltxt") && regionHeaderSize <= adtlLength)
                                {
                                    auto prefix = "CueRegion" + String (cueRegionIndex++);
                                    auto identifier     = (uint32) input->readInt();
                                    auto sampleLength   = (uint32) input->readInt();
                                    auto purpose        = (uint32) input->readInt();
                                    auto country        = (uint16) input->readShort();
                                    auto language       = (uint16) input->readShort();
                                    auto dialect        = (uint16) input->readShort();
                                    auto codePage       = (uint16) input->readShort();
                                    auto stringLength   = (int) (adtlLength - regionHeaderSize);

                                    MemoryBlock textBlock;
                                    input->readIntoMemoryBlock (textBlock, stringLength);

                                    dict[prefix + "Identifier"]   = String (identifier);
                                    dict[prefix + "SampleLength"] = String (sampleLength);
                                    dict[prefix + "Purpose"]      = String (purpose);
                                    dict[prefix + "Country"]      = String (country);
                                    dict[prefix + "Language"]     = String (language);
                                    dict[prefix + "Dialect"]      = String (dialect);
                                    dict[prefix + "CodePage"]     = String (codePage);
                                    dict[prefix + "Text"]         = textBlock.toString();
                                }

                                input->setPosition (adtlChunkEnd);
                            }
                        }
                    }
                    else if (chunkType == chunkName ("acid"))
                    {
                        AcidChunk (*input, length).addToMetadata (dict);
                    }
                    else if (chunkType == chunkName ("Trkn"))
                    {
                        MemoryBlock tracktion;
                        input->readIntoMemoryBlock (tracktion, (ssize_t) length);
                        dict[WavAudioFormat::tracktionLoopInfo] = tracktion.toString();
                    }
                    else if (chunkEnd <= input->getPosition())
                    {
                        break;
                    }
                }

                input->setPosition (chunkEnd);
            }
        }

        if (cueLabelIndex > 0)          dict["NumCueLabels"]    = String (cueLabelIndex);
        if (cueNoteIndex > 0)           dict["NumCueNotes"]     = String (cueNoteIndex);
        if (cueRegionIndex > 0)         dict["NumCueRegions"]   = String (cueRegionIndex);
        if (dict.size() > 0)            dict["MetaDataSource"]  = "WAV";

        metadataValues.addUnorderedMap (dict);
    }

    //==============================================================================
    bool readSampleData (ChannelsSlice& destChannels, int64 startSampleInFile) override
    {
        constexpr int stackBufferSize = 480 * 3 * 4; // (keep this a multiple of 3)
        char stackBuffer[stackBufferSize];
        HeapBlock<char> heapBuffer;

        if (stackBufferSize < bytesPerFrame)
            heapBuffer.malloc ((size_t) bytesPerFrame);

        auto* tempBuffer = heapBuffer != nullptr ? heapBuffer.getData() : stackBuffer;
        const auto maxFramesPerBlock = jmax (stackBufferSize, bytesPerFrame) / bytesPerFrame;

        input->setPosition (dataChunkStart + startSampleInFile * bytesPerFrame);

        while (destChannels.getNumFramesRemaining() > 0)
        {
            const auto numThisTime = (int) jmin ((int64) maxFramesPerBlock, destChannels.getNumFramesRemaining());
            auto bytesRead = input->read (tempBuffer, numThisTime * bytesPerFrame);

            if (bytesRead < numThisTime * bytesPerFrame)
            {
                jassert (bytesRead >= 0);
                zeromem (tempBuffer + bytesRead, (size_t) (numThisTime * bytesPerFrame - bytesRead));
            }

            copySampleData (bitsPerSample, usesFloatingPointData, destChannels, tempBuffer, (int) numChannels, numThisTime);
        }

        return true;
    }

    static void copySampleData (unsigned int numBitsPerSample, bool floatingPointData, ChannelsSlice& dest,
                                const void* sourceData, int numberOfChannels, int numSamples) noexcept
    {
        switch (numBitsPerSample)
        {
            case 8:     dest.writeInterleavedSamplesFrom<AudioData::UInt8, AudioData::LittleEndian> (sourceData, numberOfChannels, numSamples); break;
            case 16:    dest.writeInterleavedSamplesFrom<AudioData::Int16, AudioData::LittleEndian> (sourceData, numberOfChannels, numSamples); break;
            case 24:    dest.writeInterleavedSamplesFrom<AudioData::Int24, AudioData::LittleEndian> (sourceData, numberOfChannels, numSamples); break;
            case 32:    if (floatingPointData) dest.writeInterleavedSamplesFrom<AudioData::Float32, AudioData::LittleEndian> (sourceData, numberOfChannels, numSamples);
                        else                   dest.writeInterleavedSamplesFrom<AudioData::Int32,   AudioData::LittleEndian> (sourceData, numberOfChannels, numSamples);
                        break;
            case 64:    if (floatingPointData) dest.writeInterleavedSamplesFrom<AudioData::Float64, AudioData::LittleEndian> (sourceData, numberOfChannels, numSamples);
                        else                   jassertfalse; // 64-bit integer samples are not supported
                        break;
            default:    jassertfalse; break;
        }
    }

    template <typename FloatType>
    static void copySampleDataAsFloatingPoint (unsigned int numBitsPerSample,
                                               const bool floatingPointData,
                                               FloatType* const* destSamples,
                                               int startOffsetInDestBuffer,
                                               int numDestChannels,
                                               const void* sourceData,
                                               int numberOfChannels,
                                               int numSamples) noexcept
    {
        static_assert (std::is_same_v<FloatType, float> || std::is_same_v<FloatType, double>,
                       "This function only supports float and double types");

        using Dest = std::conditional_t<std::is_same_v<FloatType, float>, AudioData::Float32, AudioData::Float64>;

        switch (numBitsPerSample)
        {
            case 8:     ReadHelper<Dest, AudioData::UInt8, AudioData::LittleEndian>::read (destSamples, startOffsetInDestBuffer, numDestChannels, sourceData, numberOfChannels, numSamples); break;
            case 16:    ReadHelper<Dest, AudioData::Int16, AudioData::LittleEndian>::read (destSamples, startOffsetInDestBuffer, numDestChannels, sourceData, numberOfChannels, numSamples); break;
            case 24:    ReadHelper<Dest, AudioData::Int24, AudioData::LittleEndian>::read (destSamples, startOffsetInDestBuffer, numDestChannels, sourceData, numberOfChannels, numSamples); break;
            case 32:    if (floatingPointData) ReadHelper<Dest, AudioData::Float32, AudioData::LittleEndian>::read (destSamples, startOffsetInDestBuffer, numDestChannels, sourceData, numberOfChannels, numSamples);
                        else                   ReadHelper<Dest, AudioData::Int32,   AudioData::LittleEndian>::read (destSamples, startOffsetInDestBuffer, numDestChannels, sourceData, numberOfChannels, numSamples);
                        break;
            case 64:    if (floatingPointData) ReadHelper<Dest, AudioData::Float64, AudioData::LittleEndian>::read (destSamples, startOffsetInDestBuffer, numDestChannels, sourceData, numberOfChannels, numSamples);
                        else                   jassertfalse; // 64-bit integer samples are not supported
                        break;
            default:    jassertfalse; break;
        }
    }

    //==============================================================================
    AudioChannelSet getChannelLayout() override
    {
        if (channelLayout.size() == static_cast<int> (numChannels))
            return channelLayout;

        return WavFileHelpers::canonicalWavChannelSet (static_cast<int> (numChannels));
    }

    static AudioChannelSet getChannelLayoutFromMask (int dwChannelMask, size_t totalNumChannels)
    {
        AudioChannelSet wavFileChannelLayout;

        // AudioChannelSet and wav's dwChannelMask are compatible
        BigInteger channelBits (dwChannelMask);

        for (auto bit = channelBits.findNextSetBit (0); bit >= 0; bit = channelBits.findNextSetBit (bit + 1))
            wavFileChannelLayout.addChannel (static_cast<AudioChannelSet::ChannelType> (bit + 1));

        // channel layout and number of channels do not match
        if (wavFileChannelLayout.size() != static_cast<int> (totalNumChannels))
        {
            // for backward compatibility with old wav files, assume 1 or 2
            // channel wav files are mono/stereo respectively
            if (totalNumChannels <= 2 && dwChannelMask == 0)
                wavFileChannelLayout = AudioChannelSet::canonicalChannelSet (static_cast<int> (totalNumChannels));
            else
            {
                auto discreteSpeaker = static_cast<int> (AudioChannelSet::discreteChannel0);

                while (wavFileChannelLayout.size() < static_cast<int> (totalNumChannels))
                    wavFileChannelLayout.addChannel (static_cast<AudioChannelSet::ChannelType> (discreteSpeaker++));
            }
        }

        return wavFileChannelLayout;
    }

    bool hasValidFormat() const
    {
        const auto hasSupportedBitDepth = bitsPerSample == 8 || bitsPerSample == 16
                                       || bitsPerSample == 24 || bitsPerSample == 32
                                       || (bitsPerSample == 64 && usesFloatingPointData);

        return sampleRate > 0 && numChannels > 0 && hasSupportedBitDepth
            && bytesPerFrame == (int) (numChannels * bitsPerSample / 8);
    }

    int64 bwavChunkStart = 0, bwavSize = 0;
    int64 dataChunkStart = 0, dataLength = 0;
    int bytesPerFrame = 0;
    bool isRF64 = false;
    bool isSubformatOggVorbis = false;

    AudioChannelSet channelLayout;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WavAudioFormatReader)
};

//==============================================================================
class WavAudioFormatWriter final : public AudioFormatWriter
{
public:
    WavAudioFormatWriter (OutputStream* const out, const double rate,
                          const AudioChannelSet& channelLayoutToUse, const unsigned int bits,
                          const StringMap& metadataValues,
                          AudioFormatWriterOptions::SampleFormat sampleFormat)
        : AudioFormatWriter (out, wavFormatName, rate, channelLayoutToUse, bits)
    {
        using namespace WavFileHelpers;
        using SampleFormat = AudioFormatWriterOptions::SampleFormat;

        // The floating point format is only supported with a bit depth of 32 or 64
        jassert (sampleFormat != SampleFormat::floatingPoint || bits == 32 || bits == 64);

        // Only floating point format is supported with a bit depth of 64
        jassert (bits != 64 || sampleFormat != SampleFormat::integral);

        usesFloatingPointData = bits == 64 || (bits == 32 && sampleFormat != SampleFormat::integral);

        if (! metadataValues.empty())
        {
            // The meta data should have been sanitised for the WAV format.
            // If it was originally sourced from an AIFF file the MetaDataSource
            // key should be removed (or set to "WAV") once this has been done
            jassert (metadataValues.count ("MetaDataSource") == 0
                     || metadataValues.at ("MetaDataSource") != "AIFF");

            bwavChunk     = BWAVChunk::createFrom (metadataValues);
            ixmlChunk     = IXMLChunk::createFrom (metadataValues);
            axmlChunk     = AXMLChunk::createFrom (metadataValues);
            smplChunk     = SMPLChunk::createFrom (metadataValues);
            instChunk     = InstChunk::createFrom (metadataValues);
            cueChunk      = CueChunk ::createFrom (metadataValues);
            listChunk     = ListChunk::createFrom (metadataValues);
            listInfoChunk = ListInfoChunk::createFrom (metadataValues);
            acidChunk     = AcidChunk::createFrom (metadataValues);
            trckChunk     = TracktionChunk::createFrom (metadataValues);
        }

        headerPosition = out->getPosition();
        writeHeader();
    }

    ~WavAudioFormatWriter() override
    {
        writeHeader();
    }

    //==============================================================================
    bool writeSampleData (ConstChannelsSlice& source) override
    {
        jassert (source.getNumChannels() > 0); // the input must contain at least one channel!

        if (writeFailed)
            return false;

        const auto numSamples = source.getNumFramesRemaining();

        if (numSamples <= 0)
            return true;

        const auto numSamplesPerChannel = (size_t) numSamples;
        auto bytes = numChannels * numSamplesPerChannel * bitsPerSample / 8;
        tempBlock.ensureSize (bytes, false);

        switch (bitsPerSample)
        {
            case 8:     source.readInterleavedSamplesInto<AudioData::UInt8,   AudioData::LittleEndian> (tempBlock.getData(), (int) numChannels, numSamples); break;
            case 16:    source.readInterleavedSamplesInto<AudioData::Int16,   AudioData::LittleEndian> (tempBlock.getData(), (int) numChannels, numSamples); break;
            case 24:    source.readInterleavedSamplesInto<AudioData::Int24,   AudioData::LittleEndian> (tempBlock.getData(), (int) numChannels, numSamples); break;
            case 32:    if (usesFloatingPointData) source.readInterleavedSamplesInto<AudioData::Float32, AudioData::LittleEndian> (tempBlock.getData(), (int) numChannels, numSamples);
                        else                       source.readInterleavedSamplesInto<AudioData::Int32,   AudioData::LittleEndian> (tempBlock.getData(), (int) numChannels, numSamples);
                        break;
            case 64:    source.readInterleavedSamplesInto<AudioData::Float64, AudioData::LittleEndian> (tempBlock.getData(), (int) numChannels, numSamples); break;
            default:    jassertfalse; break;
        }

        if (! output->write (tempBlock.getData(), bytes))
        {
            // Failed to write to disk, so let's try writing the header.
            // If it's just run out of disk space, then if it does manage
            // to write the header, we'll still have a usable file.
            writeHeader();
            writeFailed = true;
            return false;
        }

        bytesWritten += bytes;
        lengthInSamples += (uint64) numSamples;
        return true;
    }

    bool flush() override
    {
        auto lastWritePos = output->getPosition();
        writeHeader();

        if (output->setPosition (lastWritePos))
            return true;

        // if this fails, you've given it an output stream that can't seek! It needs
        // to be able to seek back to write the header
        jassertfalse;
        return false;
    }

private:
    MemoryBlock tempBlock, bwavChunk, ixmlChunk, axmlChunk, smplChunk, instChunk, cueChunk, listChunk, listInfoChunk, acidChunk, trckChunk;
    uint64 lengthInSamples = 0, bytesWritten = 0;
    int64 headerPosition = 0;
    bool writeFailed = false;

    void writeHeader()
    {
        if ((bytesWritten & 1) != 0) // pad to an even length
            output->writeByte (0);

        using namespace WavFileHelpers;

        if (headerPosition != output->getPosition() && ! output->setPosition (headerPosition))
        {
            // if this fails, you've given it an output stream that can't seek! It needs to be
            // able to seek back to go back and write the header after the data has been written.
            jassertfalse;
            return;
        }

        const size_t bytesPerFrame = numChannels * bitsPerSample / 8;
        uint64 audioDataSize = bytesPerFrame * lengthInSamples;
        auto channelMask = getChannelMaskFromChannelLayout (channelLayout);

        const bool isRF64 = (bytesWritten >= 0x100000000LL);
        const bool isWaveFmtEx = isRF64 || (channelMask != 0);

        int64 riffChunkSize = (int64) (4 /* 'RIFF' */ + 8 + 40 /* WAVEFORMATEX */
                                       + 8 + audioDataSize + (audioDataSize & 1)
                                       + chunkSize (bwavChunk)
                                       + chunkSize (ixmlChunk)
                                       + chunkSize (axmlChunk)
                                       + chunkSize (smplChunk)
                                       + chunkSize (instChunk)
                                       + chunkSize (cueChunk)
                                       + chunkSize (listChunk)
                                       + chunkSize (listInfoChunk)
                                       + chunkSize (acidChunk)
                                       + chunkSize (trckChunk)
                                       + (8 + 28)); // (ds64 chunk)

        riffChunkSize += (riffChunkSize & 1);

        if (isRF64)
            writeChunkHeader (chunkName ("RF64"), -1);
        else
            writeChunkHeader (chunkName ("RIFF"), (int) riffChunkSize);

        output->writeInt (chunkName ("WAVE"));

        if (! isRF64)
        {
           #if ! JUCE_WAV_DO_NOT_PAD_HEADER_SIZE
            /* NB: This junk chunk is added for padding, so that the header is a fixed size
               regardless of whether it's RF64 or not. That way, we can begin recording a file,
               and when it's finished, can go back and write either a RIFF or RF64 header,
               depending on whether more than 2^32 samples were written.

               The JUCE_WAV_DO_NOT_PAD_HEADER_SIZE macro allows you to disable this feature in case
               you need to create files for crappy WAV players with bugs that stop them skipping chunks
               which they don't recognise. But DO NOT USE THIS option unless you really have no choice,
               because it means that if you write more than 2^32 samples to the file, you'll corrupt it.
            */
            writeChunkHeader (chunkName ("JUNK"), 28 + (isWaveFmtEx? 0 : 24));
            output->writeRepeatedByte (0, 28 /* ds64 */ + (isWaveFmtEx? 0 : 24));
           #endif
        }
        else
        {
           #if JUCE_WAV_DO_NOT_PAD_HEADER_SIZE
            // If you disable padding, then you MUST NOT write more than 2^32 samples to a file.
            jassertfalse;
           #endif

            writeChunkHeader (chunkName ("ds64"), 28);  // chunk size for uncompressed data (no table)
            output->writeInt64 (riffChunkSize);
            output->writeInt64 ((int64) audioDataSize);
            output->writeRepeatedByte (0, 12);
        }

        if (isWaveFmtEx)
        {
            writeChunkHeader (chunkName ("fmt "), 40);
            output->writeShort ((short) (uint16) 0xfffe); // WAVE_FORMAT_EXTENSIBLE
        }
        else
        {
            writeChunkHeader (chunkName ("fmt "), 16);

            constexpr short waveFormatIeeeFloat = 3;
            constexpr short waveFormatPcm = 1;

            output->writeShort (usesFloatingPointData ? waveFormatIeeeFloat
                                                      : waveFormatPcm);
        }

        output->writeShort ((short) numChannels);
        output->writeInt ((int) sampleRate);
        output->writeInt ((int) (uint32) ((double) bytesPerFrame * sampleRate)); // nAvgBytesPerSec
        output->writeShort ((short) bytesPerFrame); // nBlockAlign
        output->writeShort ((short) bitsPerSample); // wBitsPerSample

        if (isWaveFmtEx)
        {
            output->writeShort (22); // cbSize (size of the extension)
            output->writeShort ((short) bitsPerSample); // wValidBitsPerSample
            output->writeInt (channelMask);

            const ExtensibleWavSubFormat& subFormat = usesFloatingPointData ? IEEEFloatFormat : pcmFormat;

            output->writeInt ((int) subFormat.data1);
            output->writeShort ((short) subFormat.data2);
            output->writeShort ((short) subFormat.data3);
            output->write (subFormat.data4, sizeof (subFormat.data4));
        }

        writeChunk (bwavChunk,     chunkName ("bext"));
        writeChunk (ixmlChunk,     chunkName ("iXML"));
        writeChunk (axmlChunk,     chunkName ("axml"));
        writeChunk (smplChunk,     chunkName ("smpl"));
        writeChunk (instChunk,     chunkName ("inst"), 7);
        writeChunk (cueChunk,      chunkName ("cue "));
        writeChunk (listChunk,     chunkName ("LIST"));
        writeChunk (listInfoChunk, chunkName ("LIST"));
        writeChunk (acidChunk,     chunkName ("acid"));
        writeChunk (trckChunk,     chunkName ("Trkn"));

        writeChunkHeader (chunkName ("data"), isRF64 ? -1 : (int) (lengthInSamples * bytesPerFrame));
    }

    static size_t chunkSize (const MemoryBlock& data) noexcept     { return data.isEmpty() ? 0 : (8 + data.getSize()); }

    void writeChunkHeader (int chunkType, int size) const
    {
        output->writeInt (chunkType);
        output->writeInt (size);
    }

    void writeChunk (const MemoryBlock& data, int chunkType, int size = 0) const
    {
        if (! data.isEmpty())
        {
            writeChunkHeader (chunkType, size != 0 ? size : (int) data.getSize());
            *output << data;
        }
    }

    static int getChannelMaskFromChannelLayout (const AudioChannelSet& layout)
    {
        if (layout.isDiscreteLayout())
            return 0;

        // Don't add an extended format chunk for mono and stereo. Basically, all wav players
        // interpret a wav file with only one or two channels to be mono or stereo anyway.
        if (layout == AudioChannelSet::mono() || layout == AudioChannelSet::stereo())
            return 0;

        auto channels = layout.getChannelTypes();
        auto wavChannelMask = 0;

        for (auto channel : channels)
        {
            int wavChannelBit = static_cast<int> (channel) - 1;
            jassert (wavChannelBit >= 0 && wavChannelBit <= 31);

            wavChannelMask |= (1 << wavChannelBit);
        }

        return wavChannelMask;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WavAudioFormatWriter)
};

//==============================================================================
class MemoryMappedWavReader final : public MemoryMappedAudioFormatReader
{
public:
    MemoryMappedWavReader (const File& wavFile, const WavAudioFormatReader& reader)
        : MemoryMappedAudioFormatReader (wavFile, reader, reader.dataChunkStart,
                                         reader.dataLength, reader.bytesPerFrame)
    {
    }

    bool readSampleData (ChannelsSlice& destChannels, int64 startSampleInFile) override
    {
        const auto numSamples = (int) destChannels.getNumFramesRemaining();

        if (map == nullptr || ! mappedSection.contains (Range<int64> (startSampleInFile, startSampleInFile + numSamples)))
        {
            jassertfalse; // you must make sure that the window contains all the samples you're going to attempt to read.
            return false;
        }

        WavAudioFormatReader::copySampleData (bitsPerSample, usesFloatingPointData, destChannels,
                                              sampleToPointer (startSampleInFile), (int) numChannels, numSamples);
        return true;
    }

    void getSample (int64 sample, float* result) const noexcept override
    {
        auto num = (int) numChannels;

        if (map == nullptr || ! mappedSection.contains (sample))
        {
            jassertfalse; // you must make sure that the window contains all the samples you're going to attempt to read

            zeromem (result, (size_t) num * sizeof (float));
            return;
        }

        WavAudioFormatReader::copySampleDataAsFloatingPoint (bitsPerSample,
                                                             usesFloatingPointData,
                                                             &result,
                                                             0,
                                                             1,
                                                             sampleToPointer (sample),
                                                             1,
                                                             num);
    }

    void readMaxLevels (int64 startSampleInFile, int64 numSamples, Range<float>* results, int numChannelsToRead) override
    {
        numSamples = jmin (numSamples, lengthInSamples - startSampleInFile);

        if (map == nullptr || numSamples <= 0 || ! mappedSection.contains (Range<int64> (startSampleInFile, startSampleInFile + numSamples)))
        {
            jassert (numSamples <= 0); // you must make sure that the window contains all the samples you're going to attempt to read

            for (int i = 0; i < numChannelsToRead; ++i)
                results[i] = {};

            return;
        }

        switch (bitsPerSample)
        {
            case 8:     scanMinAndMax<AudioData::UInt8> (startSampleInFile, numSamples, results, numChannelsToRead); break;
            case 16:    scanMinAndMax<AudioData::Int16> (startSampleInFile, numSamples, results, numChannelsToRead); break;
            case 24:    scanMinAndMax<AudioData::Int24> (startSampleInFile, numSamples, results, numChannelsToRead); break;
            case 32:    if (usesFloatingPointData) scanMinAndMax<AudioData::Float32> (startSampleInFile, numSamples, results, numChannelsToRead);
                        else                       scanMinAndMax<AudioData::Int32>   (startSampleInFile, numSamples, results, numChannelsToRead);
                        break;
            case 64:    if (usesFloatingPointData) scanMinAndMax<AudioData::Float64> (startSampleInFile, numSamples, results, numChannelsToRead);
                        else                       jassertfalse; // 64-bit integer samples are not supported
                        break;
            default:    jassertfalse; break;
        }
    }

    using AudioFormatReader::readMaxLevels;

private:
    template <typename SampleType>
    void scanMinAndMax (int64 startSampleInFile, int64 numSamples, Range<float>* results, int numChannelsToRead) const noexcept
    {
        for (int i = 0; i < numChannelsToRead; ++i)
            results[i] = scanMinAndMaxInterleaved<SampleType, AudioData::LittleEndian> (i, startSampleInFile, numSamples);
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MemoryMappedWavReader)
};

//==============================================================================
WavAudioFormat::WavAudioFormat()  : AudioFormat (wavFormatName, ".wav .bwf") {}
WavAudioFormat::~WavAudioFormat() {}

Array<int> WavAudioFormat::getPossibleSampleRates()
{
    return { 8000,  11025, 12000, 16000,  22050,  32000,  44100,
             48000, 88200, 96000, 176400, 192000, 352800, 384000 };
}

Array<int> WavAudioFormat::getPossibleBitDepths()
{
    return { 8, 16, 24, 32, 64 };
}

bool WavAudioFormat::canDoStereo()  { return true; }
bool WavAudioFormat::canDoMono()    { return true; }

bool WavAudioFormat::isChannelLayoutSupported (const AudioChannelSet& channelSet)
{
    auto channelTypes = channelSet.getChannelTypes();

    // When
    if (channelSet.isDiscreteLayout())
        return true;

    // WAV supports all channel types from left ... topRearRight
    for (auto channel : channelTypes)
        if (channel < AudioChannelSet::left || channel > AudioChannelSet::topRearRight)
            return false;

    return true;
}

AudioFormatReader* WavAudioFormat::createReaderFor (InputStream* sourceStream, bool deleteStreamIfOpeningFails)
{
    std::unique_ptr<WavAudioFormatReader> r (new WavAudioFormatReader (sourceStream));

   #if JUCE_USE_OGGVORBIS
    if (r->isSubformatOggVorbis)
    {
        r->input = nullptr;
        return OggVorbisAudioFormat().createReaderFor (sourceStream, deleteStreamIfOpeningFails);
    }
   #endif

    if (r->hasValidFormat())
    {
        return r.release();
    }

    if (! deleteStreamIfOpeningFails)
        r->input = nullptr;

    return nullptr;
}

MemoryMappedAudioFormatReader* WavAudioFormat::createMemoryMappedReader (const File& file)
{
    return createMemoryMappedReader (file.createInputStream().release());
}

MemoryMappedAudioFormatReader* WavAudioFormat::createMemoryMappedReader (FileInputStream* fin)
{
    if (fin != nullptr)
    {
        WavAudioFormatReader reader (fin);

        if (reader.hasValidFormat() && reader.lengthInSamples > 0)
            return new MemoryMappedWavReader (fin->getFile(), reader);
    }

    return nullptr;
}

std::unique_ptr<AudioFormatWriter> WavAudioFormat::createWriterFor (std::unique_ptr<OutputStream>& streamToWriteTo,
                                                                    const AudioFormatWriterOptions& options)
{
    if (streamToWriteTo == nullptr || ! getPossibleBitDepths().contains (options.getBitsPerSample()))
        return nullptr;

    const auto numChannels = options.getNumChannels();
    const auto bytesPerFrame = (int64) numChannels * options.getBitsPerSample() / 8;
    const auto bytesPerSecond = (double) bytesPerFrame * options.getSampleRate();

    if (numChannels <= 0
        || std::numeric_limits<uint16>::max() < bytesPerFrame
        || (double) std::numeric_limits<uint32>::max() < bytesPerSecond)
        return nullptr;

    const auto layout = options.getChannelLayout().value_or (WavFileHelpers::canonicalWavChannelSet (numChannels));

    if (! isChannelLayoutSupported (layout))
        return nullptr;

    return std::make_unique<WavAudioFormatWriter> (std::exchange (streamToWriteTo, {}).release(),
                                                   options.getSampleRate(),
                                                   layout,
                                                   (unsigned int) options.getBitsPerSample(),
                                                   options.getMetadataValues(),
                                                   options.getSampleFormat());
}

namespace WavFileHelpers
{
    static bool slowCopyWavFileWithNewMetadata (const File& file, const StringMap& metadata)
    {
        TemporaryFile tempFile (file);
        WavAudioFormat wav;

        std::unique_ptr<AudioFormatReader> reader (wav.createReaderFor (file.createInputStream().release(), true));

        if (reader == nullptr)
            return false;

        std::unique_ptr<OutputStream> stream = tempFile.getFile().createOutputStream();
        auto writer = wav.createWriterFor (stream,
                                           AudioFormatWriter::Options{}.withSampleRate (reader->sampleRate)
                                                                       .withNumChannels ((int) reader->numChannels)
                                                                       .withBitsPerSample ((int) reader->bitsPerSample)
                                                                       .withSampleFormat (reader->usesFloatingPointData ? AudioFormatWriter::Options::SampleFormat::floatingPoint
                                                                                                                        : AudioFormatWriter::Options::SampleFormat::integral)
                                                                       .withMetadataValues (metadata));

        if (writer == nullptr)
            return false;

        bool ok = writer->writeFromAudioReader (*reader, 0, -1);
        writer.reset();
        reader.reset();

        return ok && tempFile.overwriteTargetFileWithTemporary();
    }
}

bool WavAudioFormat::replaceMetadataInFile (const File& wavFile, const StringPairArray& newMetadata)
{
    using namespace WavFileHelpers;

    std::unique_ptr<WavAudioFormatReader> reader (static_cast<WavAudioFormatReader*> (createReaderFor (wavFile.createInputStream().release(), true)));

    if (reader != nullptr)
    {
        auto bwavPos  = reader->bwavChunkStart;
        auto bwavSize = reader->bwavSize;
        reader.reset();

        if (bwavSize > 0)
        {
            auto chunk = BWAVChunk::createFrom (toMap (newMetadata));

            if (chunk.getSize() <= (size_t) bwavSize)
            {
                // the new one will fit in the space available, so write it directly
                auto oldSize = wavFile.getSize();

                {
                    FileOutputStream out (wavFile);

                    if (out.openedOk())
                    {
                        out.setPosition (bwavPos);
                        out << chunk;
                        out.setPosition (oldSize);
                    }
                }

                jassert (wavFile.getSize() == oldSize);
                return true;
            }
        }
    }

    return slowCopyWavFileWithNewMetadata (wavFile, toMap (newMetadata));
}


//==============================================================================
//==============================================================================
#if JUCE_UNIT_TESTS

struct WaveAudioFormatTests final : public UnitTest
{
    WaveAudioFormatTests()
        : UnitTest ("Wave audio format tests", UnitTestCategories::audio)
    {}

    void runTest() override
    {
        beginTest ("Setting up metadata");

        auto metadataValues = toMap (WavAudioFormat::createBWAVMetadata ("description",
                                                                         "originator",
                                                                         "originatorRef",
                                                                         Time::getCurrentTime(),
                                                                         numTestAudioBufferSamples,
                                                                         "codingHistory"));

        for (int i = numElementsInArray (WavFileHelpers::ListInfoChunk::types); --i >= 0;)
            metadataValues[WavFileHelpers::ListInfoChunk::types[i]] = WavFileHelpers::ListInfoChunk::types[i];

        const String prefixCode { "AA6Q7" }; // two letters followed by three alphanumeric characters
        const String yearOfReference { "20" }; // two digits, 20 meaning the year 2020
        const String designationCode { "00047" }; // five digits

        metadataValues[WavAudioFormat::internationalStandardRecordingCode] = prefixCode + yearOfReference + designationCode;;

        if (metadataValues.size() > 0)
            metadataValues["MetaDataSource"] = "WAV";

        const auto smplMetadata = createDefaultSMPLMetadata();
        metadataValues.insert (smplMetadata.cbegin(), smplMetadata.cend());

        WavAudioFormat format;
        MemoryBlock memoryBlock;

        StringPairArray metadataArray;
        metadataArray.addUnorderedMap (metadataValues);

        {
            beginTest ("Metadata can be written and read");

            const auto newMetadata = getMetadataAfterReading (format, writeToBlock (format, metadataValues));
            expect (newMetadata == metadataArray, "Somehow, the metadata is different!");
        }

        {
            beginTest ("Files containing a riff info source and an empty ISRC associate the source with the riffInfoSource key");
            StringMap meta { { WavAudioFormat::riffInfoSource, "customsource" },
                             { WavAudioFormat::internationalStandardRecordingCode, "" } };
            const auto mb = writeToBlock (format, meta);
            checkPatternsPresent (mb, { "INFOISRC" });
            checkPatternsNotPresent (mb, { "ISRC:", "<ebucore" });
            const auto a = getMetadataAfterReading (format, mb);
            expect (a[WavAudioFormat::riffInfoSource] == "customsource");
            expect (a[WavAudioFormat::internationalStandardRecordingCode] == "");
        }

        {
            beginTest ("Files containing a riff info source and no ISRC associate the source with both keys "
                       "for backwards compatibility");
            StringMap meta { { WavAudioFormat::riffInfoSource, "customsource" } };
            const auto mb = writeToBlock (format, meta);
            checkPatternsPresent (mb, { "INFOISRC", "ISRC:customsource", "<ebucore" });
            const auto a = getMetadataAfterReading (format, mb);
            expect (a[WavAudioFormat::riffInfoSource] == "customsource");
            expect (a[WavAudioFormat::internationalStandardRecordingCode] == "customsource");
        }

        {
            beginTest ("Files containing an ISRC associate the value with the internationalStandardRecordingCode key "
                       "and the riffInfoSource key for backwards compatibility");
            StringMap meta { { WavAudioFormat::internationalStandardRecordingCode, "AABBBCCDDDDD" } };
            const auto mb = writeToBlock (format, meta);
            checkPatternsPresent (mb, { "ISRC:AABBBCCDDDDD", "<ebucore" });
            checkPatternsNotPresent (mb, { "INFOISRC" });
            const auto a = getMetadataAfterReading (format, mb);
            expect (a[WavAudioFormat::riffInfoSource] == "AABBBCCDDDDD");
            expect (a[WavAudioFormat::internationalStandardRecordingCode] == "AABBBCCDDDDD");
        }

        {
            beginTest ("Files containing an ISRC and a riff info source associate the values with the appropriate keys");
            StringMap meta { { WavAudioFormat::riffInfoSource, "source" },
                             { WavAudioFormat::internationalStandardRecordingCode, "UUVVVXXYYYYY" } };
            const auto mb = writeToBlock (format, meta);
            checkPatternsPresent (mb, { "INFOISRC", "ISRC:UUVVVXXYYYYY", "<ebucore" });
            const auto a = getMetadataAfterReading (format, mb);
            expect (a[WavAudioFormat::riffInfoSource] == "source");
            expect (a[WavAudioFormat::internationalStandardRecordingCode] == "UUVVVXXYYYYY");
        }

        {
            beginTest ("Files containing ASWG metadata read and write correctly");
            MemoryBlock block;
            StringMap meta;

            for (const auto& key : WavFileHelpers::IXMLChunk::aswgMetadataKeys)
                meta[key] = "Test123&<>";

            {
                const auto writerOptions = AudioFormatWriterOptions{}.withSampleRate (48000.0)
                                                                     .withNumChannels (1)
                                                                     .withBitsPerSample (32)
                                                                     .withMetadataValues (meta);

                std::unique_ptr<OutputStream> stream = std::make_unique<MemoryOutputStream> (block, false);
                auto writer = format.createWriterFor (stream, writerOptions);
                expect (writer != nullptr);
            }

            expect ([&]
            {
                auto input = std::make_unique<MemoryInputStream> (block, false);

                while (! input->isExhausted())
                {
                    char chunkType[4] {};
                    auto pos = input->getPosition();

                    input->read (chunkType, 4);

                    if (memcmp (chunkType, "iXML", 4) == 0)
                    {
                        auto length = (uint32) input->readInt();

                        MemoryBlock xmlBlock;
                        input->readIntoMemoryBlock (xmlBlock, (ssize_t) length);

                        return parseXML (xmlBlock.toString()) != nullptr;
                    }

                    input->setPosition (pos + 1);
                }

                return false;
            }());

            {
                auto reader = rawToUniquePtr (WavAudioFormat().createReaderFor (new MemoryInputStream (block, false), true));
                expect (reader != nullptr);

                for (const auto& [key, oldValue] : meta)
                {
                    const auto newValue = reader->metadataValues.getValue (key, "");
                    expectEquals (oldValue, newValue);
                }

                expect (reader->metadataValues.getValue (WavAudioFormat::aswgVersion, "") == "3.01");
            }
        }

        {
            beginTest ("Writing 32-bit integer samples should work");

            const auto minimum = std::numeric_limits<int>::min();
            const auto maximum = std::numeric_limits<int>::max();

            std::vector<int> dataIn { minimum,
                                      minimum + 1,
                                      minimum + 999,
                                      0,
                                      1,
                                      maximum - 1001,
                                      maximum - 1,
                                      maximum };

            const int* ptr = dataIn.data();

            WavFormatWriterTestData integralTestData { &ptr,
                                                       dataIn.size(),
                                                       AudioFormatWriterOptions::SampleFormat::integral };

            auto* reader = integralTestData.getReader();

            if (reader == nullptr)
            {
                expect (false, "WavFormatReader should be non-null");
                return;
            }

            std::vector<int> dataOut ((size_t) reader->lengthInSamples);
            int* const outPtr = dataOut.data();
            reader->read (&outPtr, 1, 0, (int) dataOut.size(), false);

            expect (reader->usesFloatingPointData == false);
            expect (dataIn == dataOut);
        }

        {
            beginTest ("Writing 32-bit float samples should work");

            std::vector<float> dataIn { -1.0f,
                                        -0.8f,
                                        0.0f,
                                        0.8f,
                                        1.0f };

            const float* ptr = dataIn.data();

            WavFormatWriterTestData floatingPointTestData { &ptr,
                                                            dataIn.size(),
                                                            AudioFormatWriterOptions::SampleFormat::floatingPoint };

            auto* reader = floatingPointTestData.getReader();

            if (reader == nullptr)
            {
                expect (false, "WavFormatReader should be non-null");
                return;
            }

            std::vector<float> dataOut ((size_t) reader->lengthInSamples);
            float* const outPtr = dataOut.data();
            reader->read (&outPtr, 1, 0, (int) dataOut.size());

            expect (reader->usesFloatingPointData == true);
            expect (dataIn.size() == dataOut.size());

            for (auto [index, value] : enumerate (dataOut, size_t{}))
                expect (approximatelyEqual (value, dataIn[index]));
        }

        {
            beginTest ("Writing 64-bit float samples should work");

            // Let's go past 8 decimals but stay below 15 to be in the double's
            // range for accurate decimals.
            std::vector<double> dataIn { -1.0,
                                         -0.8,
                                         -0.61234567890123,
                                          0.0,
                                          0.31234567890123,
                                          0.8,
                                          1.0 };

            const auto* channelPtr = dataIn.data();

            WavFormatWriterTestData floatingPointTestData { &channelPtr,
                                                            dataIn.size(),
                                                            AudioFormatWriterOptions::SampleFormat::floatingPoint };

            auto* reader = floatingPointTestData.getReader();

            if (reader == nullptr)
            {
                expect (false, "WavFormatReader should be non-null");
                return;
            }

            std::vector<double> dataOut ((size_t) reader->lengthInSamples);
            double* const outPtr = dataOut.data();
            reader->read (&outPtr, 1, 0, (int) dataOut.size(), false);

            expect (reader->usesFloatingPointData == true);
            expect (dataIn.size() == dataOut.size());

            for (auto [index, value] : enumerate (dataOut, size_t{}))
                expect (exactlyEqual (value, dataIn[index]));
        }

        for (const auto sampleFormat : { AudioFormatWriterOptions::SampleFormat::automatic,
                                         AudioFormatWriterOptions::SampleFormat::floatingPoint })
        {
            beginTest ("Writing double samples to a 32-bit float file should work");

            std::vector<double> dataIn { -1.0,
                                         -0.8,
                                         -0.61234567890123,
                                          0.0,
                                          0.31234567890123,
                                          0.8,
                                          1.0 };

            const auto* channelPtr = dataIn.data();

            WavFormatWriterTestData floatingPointTestData { &channelPtr,
                                                            dataIn.size(),
                                                            sampleFormat,
                                                            32 };

            auto* reader = floatingPointTestData.getReader();

            if (reader == nullptr)
            {
                expect (false, "WavFormatReader should be non-null");
                return;
            }

            std::vector<float> dataOut ((size_t) reader->lengthInSamples);
            float* const outPtr = dataOut.data();
            reader->read (&outPtr, 1, 0, (int) dataOut.size());

            expect (reader->usesFloatingPointData == true);
            expect (reader->bitsPerSample == 32);
            expect (dataIn.size() == dataOut.size());

            for (auto [index, value] : enumerate (dataOut, size_t{}))
                expect (approximatelyEqual (value, (float) dataIn[index]));
        }

        {
            beginTest ("Replacing the metadata in a 64-bit float file preserves the samples");

            const std::vector<double> dataIn { -1.0,
                                               -0.8,
                                               -0.61234567890123,
                                                0.0,
                                                0.31234567890123,
                                                0.8,
                                                1.0 };

            expectReplacingMetadataPreservesSamples (dataIn, 64, AudioFormatWriterOptions::SampleFormat::floatingPoint);
        }

        {
            beginTest ("Replacing the metadata in a 32-bit integer file preserves the sample format and the samples");

            const auto minimum = std::numeric_limits<int>::min();
            const auto maximum = std::numeric_limits<int>::max();

            const std::vector<int> dataIn { minimum,
                                            minimum + 1,
                                            minimum + 999,
                                            0,
                                            1,
                                            maximum - 1001,
                                            maximum - 1,
                                            maximum };

            expectReplacingMetadataPreservesSamples (dataIn, 32, AudioFormatWriterOptions::SampleFormat::integral);
        }

        for (const auto bitsPerSample : { 8, 16, 24, 32 })
        {
            beginTest ("Writing double samples to a " + String (bitsPerSample) + "-bit integer file should work");

            std::vector<double> dataIn { -1.0,
                                         -0.8,
                                         -0.61234567890123,
                                          0.0,
                                          0.31234567890123,
                                          0.8,
                                          1.0 };

            const auto* channelPtr = dataIn.data();

            WavFormatWriterTestData integralTestData { &channelPtr,
                                                       dataIn.size(),
                                                       AudioFormatWriterOptions::SampleFormat::integral,
                                                       bitsPerSample };

            auto* reader = integralTestData.getReader();

            if (reader == nullptr)
            {
                expect (false, "WavFormatReader should be non-null");
                return;
            }

            std::vector<double> dataOut ((size_t) reader->lengthInSamples);
            double* const outPtr = dataOut.data();
            reader->read (&outPtr, 1, 0, (int) dataOut.size(), false);

            expect (reader->usesFloatingPointData == false);
            expect ((int) reader->bitsPerSample == bitsPerSample);
            expect (dataIn.size() == dataOut.size());

            // The samples should be accurate to a single quantisation step
            const auto tolerance = std::ldexp (1.0, 1 - bitsPerSample);

            for (auto [index, value] : enumerate (dataOut, size_t{}))
                expect (std::abs (value - dataIn[index]) <= tolerance);
        }

        {
            beginTest ("Single-precision samples can be written to and read from a 64-bit float file");

            std::vector<float> dataIn { -1.0f,
                                        -0.8f,
                                        0.0f,
                                        0.8f,
                                        1.0f };

            const float* ptr = dataIn.data();

            WavFormatWriterTestData floatingPointTestData { &ptr,
                                                            dataIn.size(),
                                                            AudioFormatWriterOptions::SampleFormat::floatingPoint,
                                                            64 };

            auto* reader = floatingPointTestData.getReader();

            if (reader == nullptr)
            {
                expect (false, "WavFormatReader should be non-null");
                return;
            }

            expect (reader->usesFloatingPointData == true);
            expect (reader->bitsPerSample == 64);
            expect ((size_t) reader->lengthInSamples == dataIn.size());

            std::vector<double> doublesOut ((size_t) reader->lengthInSamples);
            double* const doublesOutPtr = doublesOut.data();
            reader->read (&doublesOutPtr, 1, 0, (int) doublesOut.size(), false);

            for (auto [index, value] : enumerate (doublesOut, size_t{}))
                expect (exactlyEqual (value, (double) dataIn[index]));

            std::vector<float> floatsOut ((size_t) reader->lengthInSamples);
            float* const floatsOutPtr = floatsOut.data();
            reader->read (&floatsOutPtr, 1, 0, (int) floatsOut.size());

            for (auto [index, value] : enumerate (floatsOut, size_t{}))
                expect (exactlyEqual (value, dataIn[index]));
        }

        {
            beginTest ("Memory-mapped readers can read 64-bit float files");

            const std::vector<double> left  { -1.0, -0.61234567890123, 0.0, 0.31234567890123, 0.8, 1.0 };
            const std::vector<double> right { 0.5, 0.25, -0.25, -0.5, 0.125, -0.75 };
            const auto numSamples = (int) left.size();

            TemporaryFile tempFile (".wav");
            const auto file = tempFile.getFile();

            WavAudioFormat wavFormat;

            {
                std::unique_ptr<OutputStream> stream = file.createOutputStream();
                auto writer = wavFormat.createWriterFor (stream,
                                                         AudioFormatWriterOptions{}.withSampleRate (48000.0)
                                                                                   .withNumChannels (2)
                                                                                   .withBitsPerSample (64));
                expect (writer != nullptr);

                if (writer == nullptr)
                    return;

                const double* channels[] { left.data(), right.data() };
                expect (writer->writeFromDoubleArrays (channels, 2, numSamples));
            }

            auto reader = rawToUniquePtr (wavFormat.createMemoryMappedReader (file));
            expect (reader != nullptr);

            if (reader == nullptr)
                return;

            expect (reader->mapEntireFile());
            expect (reader->bitsPerSample == 64);
            expect (reader->usesFloatingPointData == true);

            std::vector<double> leftOut ((size_t) numSamples), rightOut ((size_t) numSamples);
            double* const outPtrs[] { leftOut.data(), rightOut.data() };
            expect (reader->read (outPtrs, 2, 0, numSamples, false));

            expect (left == leftOut);
            expect (right == rightOut);

            constexpr auto sentinel = 1234.5f;

            for (int i = 0; i < numSamples; ++i)
            {
                float result[] { sentinel, sentinel };
                reader->getSample (i, result);

                expect (exactlyEqual (result[0], (float) left[(size_t) i]));
                expect (exactlyEqual (result[1], (float) right[(size_t) i]));
            }

            Range<float> levels[] { { sentinel, sentinel }, { sentinel, sentinel } };
            reader->readMaxLevels (0, numSamples, levels, 2);

            expect (levels[0] == Range<float> (-1.0f, 1.0f));
            expect (levels[1] == Range<float> (-0.75f, 0.5f));
        }

        {
            beginTest ("An odd-length data chunk at the end of the file without a pad byte can be read");

            const auto wav = createPcm8Wav (5, { 0x80, 0x81, 0x7f, 0x80, 0x82 });
            const auto reader = createReader (wav);
            expect (reader != nullptr);

            if (reader != nullptr)
            {
                expectEquals ((int) reader->sampleRate, 44100);
                expectEquals (reader->lengthInSamples, (int64) 5);
            }
        }

        {
            beginTest ("A data chunk claiming more bytes than the stream contains is not read");

            const auto wav = createPcm8Wav (1000, { 0x80, 0x81, 0x7f, 0x80, 0x82, 0x83 });
            const auto reader = createReader (wav);
            expect (reader == nullptr || reader->lengthInSamples == 0);
        }

        {
            beginTest ("A final odd-length LIST chunk without a pad byte can be read");

            const auto wav = createPcm8Wav (6, { 0x80, 0x81, 0x7f, 0x80, 0x82, 0x83 }, [] (OutputStream& out)
            {
                out.writeInt (WavFileHelpers::chunkName ("LIST"));
                out.writeInt (19);                                  // 4 + 8 + 7: odd, and no pad byte follows
                out.writeInt (WavFileHelpers::chunkName ("adtl"));
                out.writeInt (WavFileHelpers::chunkName ("labl"));
                out.writeInt (7);                                   // a cue ID plus three bytes of text
                out.writeInt (1);
                out.write ("ab\0", 3);
            });

            const auto reader = createReader (wav);
            expect (reader != nullptr);

            if (reader != nullptr)
            {
                expectEquals (reader->lengthInSamples, (int64) 6);
                expectEquals (reader->metadataValues["CueLabel0Text"], String ("ab"));
            }
        }

        {
            beginTest ("Files declaring an unsupported bit depth are rejected");

            const auto wav = createPcmWav (1, 12, 8, std::vector<uint8> (8, 0x80));
            expect (createReader (wav) == nullptr);
        }

        {
            beginTest ("Files with the maximum channel count can be read");

            // 8-bit is the widest depth for which a frame of the maximum channel count fits the block-align field
            constexpr auto numChannels = std::numeric_limits<uint16>::max();
            constexpr int numFrames = 2;
            const auto dataBytes = createInterleavedPattern (numChannels, numFrames);

            const auto wav = createPcmWav (numChannels, 8, (uint32) dataBytes.size(), dataBytes);
            const auto reader = createReader (wav);
            expect (reader != nullptr);

            if (reader == nullptr)
                return;

            expectEquals ((int) reader->numChannels, (int) numChannels);
            expectEquals (reader->lengthInSamples, (int64) numFrames);

            AudioBuffer<float> result (numChannels, numFrames);
            expect (reader->read (&result, 0, numFrames, 0, true, true));

            for (const int channel : { 0, 1, (int) numChannels - 1 })
                for (int frame = 0; frame < numFrames; ++frame)
                    expect (approximatelyEqual (result.getSample (channel, frame), expectedUnsigned8BitSample (channel, frame)));
        }

        {
            beginTest ("Writers are not created for channel counts or frame sizes that the header cannot describe");

            constexpr auto maxChannels = std::numeric_limits<uint16>::max();

            expect (createWriter (0, 8) == nullptr);
            expect (createWriter (maxChannels + 1, 8) == nullptr);
            expect (createWriter (maxChannels, 16) == nullptr);
            expect (createWriter (maxChannels, 8, 96000.0) == nullptr);
            expect (createWriter (maxChannels, 8) != nullptr);
        }

        {
            beginTest ("Implausibly large metadata chunks are skipped");

            const auto wav = createPcm8Wav (2, { 0x80, 0x81 }, [] (OutputStream& out)
            {
                out.writeInt (WavFileHelpers::chunkName ("bext"));
                out.writeInt ((int) 0x80000000);
            });

            // A stream of unknown length can't reject the chunk for being longer than the stream
            const auto reader = rawToUniquePtr (WavAudioFormat().createReaderFor (new UnknownLengthInputStream (wav), true));
            expect (reader != nullptr);

            if (reader != nullptr)
            {
                expectEquals (reader->lengthInSamples, (int64) 2);
                expect (! reader->metadataValues.containsKey (WavAudioFormat::bwavDescription));
            }
        }

        {
            beginTest ("Malformed cue label sub-chunks are not read beyond their LIST chunk");

            const auto wav = createPcm8Wav (2, { 0x80, 0x81 }, [] (OutputStream& out)
            {
                out.writeInt (WavFileHelpers::chunkName ("LIST"));
                out.writeInt (4 + 8 + 2 + 8 + 7 + 1);               // adtl, a truncated label, a valid label and its pad byte
                out.writeInt (WavFileHelpers::chunkName ("adtl"));
                out.writeInt (WavFileHelpers::chunkName ("labl"));
                out.writeInt (2);                                   // too short to hold a cue ID
                out.writeShort (0);
                out.writeInt (WavFileHelpers::chunkName ("labl"));
                out.writeInt (7);
                out.writeInt (1);
                out.write ("ab\0", 3);
                out.writeByte (0);

                out.writeInt (WavFileHelpers::chunkName ("LIST"));
                out.writeInt (4 + 8);                               // adtl and a note header with no body
                out.writeInt (WavFileHelpers::chunkName ("adtl"));
                out.writeInt (WavFileHelpers::chunkName ("note"));
                out.writeInt (1000);                                // longer than the enclosing chunk
            });

            const auto reader = createReader (wav);
            expect (reader != nullptr);

            if (reader != nullptr)
            {
                expectEquals (reader->metadataValues["NumCueLabels"], String ("1"));
                expectEquals (reader->metadataValues["CueLabel0Text"], String ("ab"));
                expect (! reader->metadataValues.containsKey ("CueNote0Text"));
            }
        }

        {
            beginTest ("A truncated LIST chunk on a stream of unknown length does not hang the reader");

            const auto wav = createPcm8Wav (2, { 0x80, 0x81 }, [] (OutputStream& out)
            {
                out.writeInt (WavFileHelpers::chunkName ("LIST"));
                out.writeInt (100);                                 // claims more than the stream holds
                out.writeInt (WavFileHelpers::chunkName ("adtl"));
            });

            const auto reader = rawToUniquePtr (WavAudioFormat().createReaderFor (new UnknownLengthInputStream (wav), true));
            expect (reader != nullptr);

            if (reader != nullptr)
                expectEquals (reader->lengthInSamples, (int64) 2);
        }
    }

private:
    /*  Writes the samples to a file with the specified format, replaces the metadata in the file,
        and checks that the format and the samples are unchanged.
    */
    template <typename SampleType>
    void expectReplacingMetadataPreservesSamples (const std::vector<SampleType>& dataIn,
                                                  int bitsPerSample,
                                                  AudioFormatWriterOptions::SampleFormat sampleFormat)
    {
        static_assert (std::is_same_v<SampleType, int> || std::is_same_v<SampleType, double>,
                       "This function only supports int and double types");

        TemporaryFile tempFile (".wav");
        const auto file = tempFile.getFile();

        WavAudioFormat wavFormat;

        {
            std::unique_ptr<OutputStream> stream = file.createOutputStream();
            auto writer = wavFormat.createWriterFor (stream,
                                                     AudioFormatWriterOptions{}.withSampleRate (48000.0)
                                                                               .withNumChannels (1)
                                                                               .withBitsPerSample (bitsPerSample)
                                                                               .withSampleFormat (sampleFormat));
            expect (writer != nullptr);

            if (writer == nullptr)
                return;

            const SampleType* channels[] { dataIn.data() };
            ConstChannelsSlice source (Span<const SampleType* const> (channels, 1), (int64) dataIn.size());
            expect (writer->writeSampleData (source));
        }

        StringPairArray newMetadata;
        newMetadata.set (WavAudioFormat::riffInfoTitle, "title");
        expect (wavFormat.replaceMetadataInFile (file, newMetadata));

        auto reader = rawToUniquePtr (wavFormat.createReaderFor (file.createInputStream().release(), true));
        expect (reader != nullptr);

        if (reader == nullptr)
            return;

        expect ((int) reader->bitsPerSample == bitsPerSample);
        expect (reader->usesFloatingPointData == (sampleFormat == AudioFormatWriterOptions::SampleFormat::floatingPoint));
        expect (reader->metadataValues.getValue (WavAudioFormat::riffInfoTitle, "") == "title");
        expect ((size_t) reader->lengthInSamples == dataIn.size());

        std::vector<SampleType> dataOut ((size_t) reader->lengthInSamples);
        SampleType* const outPtr = dataOut.data();
        reader->read (&outPtr, 1, 0, (int) dataOut.size(), false);

        expect (dataIn == dataOut);
    }

    template <typename SampleType>
    struct WavFormatWriterTestData
    {
        static_assert (detail::isSupportedSampleType<SampleType>,
                      "WavFormatWriterTestData only supports int, float and double types");

        WavFormatWriterTestData (const SampleType** ptr,
                                 size_t numSamples,
                                 AudioFormatWriterOptions::SampleFormat sampleFormat,
                                 int bitsPerSample = std::is_same_v<SampleType, double> ? 64 : 32)
        {
            const auto writerOptions = AudioFormatWriterOptions{}.withSampleRate (48000.0)
                                                                 .withNumChannels (1)
                                                                 .withBitsPerSample (bitsPerSample)
                                                                 .withSampleFormat (sampleFormat);

            WavAudioFormat format;

            {
                std::unique_ptr<OutputStream> stream = std::make_unique<MemoryOutputStream> (block, false);
                auto writer = format.createWriterFor (stream, writerOptions);

                ConstChannelsSlice source (Span<const SampleType* const> (ptr, 1), (int64) numSamples);
                writer->writeSampleData (source);
            }

            reader = rawToUniquePtr (format.createReaderFor (new MemoryInputStream (block, false), true));
        }

        AudioFormatReader* getReader()
        {
            return reader.get();
        }

    private:
        MemoryBlock block;
        std::unique_ptr<AudioFormatReader> reader;
    };

    // Reads from a block without reporting its length, as a network stream might
    struct UnknownLengthInputStream final : public MemoryInputStream
    {
        explicit UnknownLengthInputStream (const MemoryBlock& mb) : MemoryInputStream (mb, true) {}

        int64 getTotalLength() override { return -1; }
    };

    MemoryBlock writeToBlock (WavAudioFormat& format, const StringMap& meta)
    {
        MemoryBlock mb;

        {
            const auto writerOptions = AudioFormatWriterOptions{}.withSampleRate (44100.0)
                                                                 .withNumChannels ((int) numTestAudioBufferChannels)
                                                                 .withBitsPerSample (16)
                                                                 .withMetadataValues (meta);

            // The destructor of the writer will modify the block, so make sure that we've
            // destroyed the writer before returning the block!
            std::unique_ptr<OutputStream> stream = std::make_unique<MemoryOutputStream> (mb, false);
            auto writer = format.createWriterFor (stream, writerOptions);

            expect (writer != nullptr);
            AudioBuffer<float> buffer (numTestAudioBufferChannels, numTestAudioBufferSamples);
            expect (writer->writeFromAudioSampleBuffer (buffer, 0, numTestAudioBufferSamples));
        }

        return mb;
    }

    /*  Creates a minimal PCM wav file. The declared length of the data chunk may differ from
        the number of data bytes actually written, in order to simulate malformed files.
    */
    static MemoryBlock createPcmWav (uint16 numChannels,
                                     uint16 bitsPerSample,
                                     uint32 declaredDataLength,
                                     const std::vector<uint8>& dataBytes,
                                     const std::function<void (OutputStream&)>& appendTrailingChunks = nullptr)
    {
        using namespace WavFileHelpers;

        constexpr int sampleRate = 44100;
        const auto bytesPerFrame = numChannels * bitsPerSample / 8;

        // The block-align field is 16 bits wide, so this helper can't describe a wider frame
        jassert (bytesPerFrame <= std::numeric_limits<uint16>::max());

        MemoryOutputStream body;
        body.writeInt (chunkName ("WAVE"));

        body.writeInt (chunkName ("fmt "));
        body.writeInt (16);
        body.writeShort (1);                            // WAVE_FORMAT_PCM
        body.writeShort ((short) numChannels);
        body.writeInt (sampleRate);
        body.writeInt (sampleRate * bytesPerFrame);     // bytes per second
        body.writeShort ((short) bytesPerFrame);        // block align
        body.writeShort ((short) bitsPerSample);

        body.writeInt (chunkName ("data"));
        body.writeInt ((int) declaredDataLength);
        body.write (dataBytes.data(), dataBytes.size());

        if (appendTrailingChunks != nullptr)
            appendTrailingChunks (body);

        MemoryOutputStream out;
        out.writeInt (chunkName ("RIFF"));
        out.writeInt ((int) body.getDataSize());
        out.write (body.getData(), body.getDataSize());
        return out.getMemoryBlock();
    }

    static MemoryBlock createPcm8Wav (uint32 declaredDataLength,
                                      const std::vector<uint8>& dataBytes,
                                      const std::function<void (OutputStream&)>& appendTrailingChunks = nullptr)
    {
        return createPcmWav (1, 8, declaredDataLength, dataBytes, appendTrailingChunks);
    }

    static std::unique_ptr<AudioFormatReader> createReader (const MemoryBlock& mb)
    {
        return rawToUniquePtr (WavAudioFormat().createReaderFor (new MemoryInputStream (mb, true), true));
    }

    static std::unique_ptr<AudioFormatWriter> createWriter (int numChannels, int bitsPerSample, double sampleRate = 44100.0)
    {
        std::unique_ptr<OutputStream> stream = std::make_unique<MemoryOutputStream>();

        return WavAudioFormat().createWriterFor (stream, AudioFormatWriterOptions{}.withSampleRate (sampleRate)
                                                                                   .withNumChannels (numChannels)
                                                                                   .withBitsPerSample (bitsPerSample));
    }

    // Interleaved 8-bit sample data in which each sample identifies its channel and frame.
    static std::vector<uint8> createInterleavedPattern (int numChannels, int numFrames)
    {
        std::vector<uint8> bytes;

        for (int frame = 0; frame < numFrames; ++frame)
            for (int channel = 0; channel < numChannels; ++channel)
                bytes.push_back ((uint8) (channel + frame));

        return bytes;
    }

    static float expectedUnsigned8BitSample (int channel, int frame)
    {
        return (float) ((uint8) (channel + frame) - 128) / 128.0f;
    }

    StringPairArray getMetadataAfterReading (WavAudioFormat& format, const MemoryBlock& mb)
    {
        auto reader = rawToUniquePtr (format.createReaderFor (new MemoryInputStream (mb, false), true));
        expect (reader != nullptr);
        return reader->metadataValues;
    }

    template <typename Fn>
    void checkPatterns (const MemoryBlock& mb, const std::vector<std::string>& patterns, Fn&& fn)
    {
        for (const auto& pattern : patterns)
        {
            const auto begin = static_cast<const char*> (mb.getData());
            const auto end = begin + mb.getSize();
            expect (fn (std::search (begin, end, pattern.begin(), pattern.end()), end));
        }
    }

    void checkPatternsPresent (const MemoryBlock& mb, const std::vector<std::string>& patterns)
    {
        checkPatterns (mb, patterns, std::not_equal_to<>{});
    }

    void checkPatternsNotPresent (const MemoryBlock& mb, const std::vector<std::string>& patterns)
    {
        checkPatterns (mb, patterns, std::equal_to<>{});
    }

    enum
    {
        numTestAudioBufferChannels = 2,
        numTestAudioBufferSamples = 256
    };

    static StringMap createDefaultSMPLMetadata()
    {
        StringMap m;

        m["Manufacturer"] = "0";
        m["Product"] = "0";
        m["SamplePeriod"] = "0";
        m["MidiUnityNote"] = "60";
        m["MidiPitchFraction"] = "0";
        m["SmpteFormat"] = "0";
        m["SmpteOffset"] = "0";
        m["NumSampleLoops"] = "0";
        m["SamplerData"] = "0";

        return m;
    }

    JUCE_DECLARE_NON_COPYABLE (WaveAudioFormatTests)
};

static const WaveAudioFormatTests waveAudioFormatTests;

#endif

} // namespace juce
