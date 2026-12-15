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

#include <juce_audio_processors_headless/format_types/juce_AU_Shared.h>

namespace juce
{

class AudioUnitPluginFormatTests final : public UnitTest
{
public:
    AudioUnitPluginFormatTests()
        : UnitTest ("AU Hosting", UnitTestCategories::audioProcessors)
    {
    }

    void runTest() override
    {
        beginTest ("Permissive audio processor produces layout [-1, -2]");
        {
            struct ProcA : public MockAudioProcessor
            {
                ProcA()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo())
                                                           .withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout&) const override
                {
                    return true;
                }
            };

            ProcA processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { -1, -2 } });
        }

        beginTest ("Audio processor with matched I/O produces layout [-1, -1]");
        {
            struct ProcB : public MockAudioProcessor
            {
                ProcB()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo())
                                                           .withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    return l.getMainInputChannelSet() == l.getMainOutputChannelSet();
                }
            };

            ProcB processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { -1, -1 } });
        }

        beginTest ("Audio processor that supports any input with a two-channel output produces layout [-1, 2]");
        {
            struct ProcC : public MockAudioProcessor
            {
                ProcC()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::stereo())
                                                           .withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    return l.getMainOutputChannelSet() == AudioChannelSet::stereo();
                }
            };

            ProcC processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { -1, 2 } });
        }

        beginTest ("Audio processor that supports any output with a 6-channel input produces layout [6, -1]");
        {
            struct ProcD : public MockAudioProcessor
            {
                ProcD()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::create5point1())
                                                           .withOutput ("Output", AudioChannelSet::create5point1())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    return l.getMainInputChannelSet() == AudioChannelSet::create5point1();
                }
            };

            ProcD processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { 6, -1 } });
        }

        beginTest ("Audio processor that supports both above layouts produces [-1, 2] and [6, -1]");
        {
            struct ProcE : public MockAudioProcessor
            {
                ProcE()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::create5point1())
                                                           .withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    return l.getMainOutputChannelSet() == AudioChannelSet::stereo()
                        || l.getMainInputChannelSet() == AudioChannelSet::create5point1();
                }
            };

            ProcE processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { -1, 2 },
                                          AudioUnitHelpers::Channels { 6, -1 } });
        }

        beginTest ("Audio processor that supports only stereo and 5.1 produces [2, 2], [6, 6], [2, 6], and [6, 2]");
        {
            struct ProcF : public MockAudioProcessor
            {
                ProcF()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::create5point1())
                                                           .withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    const std::array supported { AudioChannelSet::stereo(), AudioChannelSet::create5point1() };

                    return std::find (supported.begin(), supported.end(), l.getMainInputChannelSet()) != supported.end()
                        && std::find (supported.begin(), supported.end(), l.getMainOutputChannelSet()) != supported.end();
                }
            };

            ProcF processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { 2, 2 },
                                          AudioUnitHelpers::Channels { 2, 6 },
                                          AudioUnitHelpers::Channels { 6, 2 },
                                          AudioUnitHelpers::Channels { 6, 6 } });
        }

        beginTest ("Complex layout is supported");
        {
            struct ProcG : public MockAudioProcessor
            {
                ProcG()
                    : MockAudioProcessor (BusesProperties().withInput ("Input", AudioChannelSet::create9point1point6())
                                                           .withOutput ("Output", AudioChannelSet::create9point1point6())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    using ACS = juce::AudioChannelSet;

                    const auto input = l.getMainInputChannelSet();
                    const auto output = l.getMainOutputChannelSet();

                    if (output == ACS::mono())
                        return input == ACS::mono();

                    if (output == ACS::stereo())
                        return input == ACS::mono() || input == ACS::stereo();

                    if (output == ACS::create9point1point6())
                    {
                        return input == ACS::mono()
                            || input == ACS::stereo()
                            || input == ACS::createLCR()
                            || input == ACS::quadraphonic()
                            || input == ACS::create5point0()
                            || input == ACS::create5point1()
                            || input == ACS::create7point0()
                            || input == ACS::create7point1()
                            || input == ACS::create7point0point2()
                            || input == ACS::create5point1point4()
                            || input == ACS::create7point0point4()
                            || input == ACS::create7point1point4()
                            || input == ACS::create7point0point6()
                            || input == ACS::create7point1point6()
                            || input == ACS::create9point0point6()
                            || input == ACS::create9point1point6();
                    }

                    return false;
                }
            };

            ProcG processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { 1, 1 },
                                          AudioUnitHelpers::Channels { 1, 2 },
                                          AudioUnitHelpers::Channels { 2, 2 },
                                          AudioUnitHelpers::Channels { 1, 16 },
                                          AudioUnitHelpers::Channels { 2, 16 },
                                          AudioUnitHelpers::Channels { 3, 16 },
                                          AudioUnitHelpers::Channels { 4, 16 },
                                          AudioUnitHelpers::Channels { 5, 16 },
                                          AudioUnitHelpers::Channels { 6, 16 },
                                          AudioUnitHelpers::Channels { 7, 16 },
                                          AudioUnitHelpers::Channels { 8, 16 },
                                          AudioUnitHelpers::Channels { 9, 16 },
                                          AudioUnitHelpers::Channels { 10, 16 },
                                          AudioUnitHelpers::Channels { 11, 16 },
                                          AudioUnitHelpers::Channels { 12, 16 },
                                          AudioUnitHelpers::Channels { 13, 16 },
                                          AudioUnitHelpers::Channels { 14, 16 },
                                          AudioUnitHelpers::Channels { 15, 16 },
                                          AudioUnitHelpers::Channels { 16, 16 } });
        }

        beginTest ("Audio processor that supports only stereo out reports [0, 2]");
        {
            struct ProcH : public MockAudioProcessor
            {
                ProcH()
                    : MockAudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    return l.inputBuses.isEmpty() && l.getMainOutputChannelSet() == AudioChannelSet::stereo();
                }
            };

            ProcH processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { 0, 2 } });
        }

        beginTest ("Audio processor that supports any out but no in reports [0, -1]");
        {
            struct ProcI : public MockAudioProcessor
            {
                ProcI()
                    : MockAudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo())) {}

                bool isBusesLayoutSupported (const BusesLayout& l) const override
                {
                    return l.inputBuses.isEmpty();
                }
            };

            ProcI processor;
            const auto layouts = AudioUnitHelpers::getAUChannelInfo (processor);
            expect (layouts == std::set { AudioUnitHelpers::Channels { 0, -1 } });
        }

        runHostedParameterTests();
    }

private:
    //==============================================================================
    /*  A minimal Audio Unit with a single parameter and no buses, that can be hosted without being
        installed on the system.

        Some plug-ins only publish their parameter list once they've been initialised. The late
        variant of this Audio Unit does the same.
    */
    class FakeAudioUnit
    {
    public:
        static constexpr AudioUnitParameterID paramID = 11;
        static constexpr AudioUnitParameterValue defaultValue = 1.0f;

        static std::unique_ptr<AudioPluginInstance> createInstance (bool publishesParametersLate)
        {
            [[maybe_unused]] static const auto registered = std::invoke ([]
            {
                for (const auto subType : { earlySubType, lateSubType })
                {
                    const AudioComponentDescription desc { kAudioUnitType_Effect,
                                                           ByteOrder::bigEndianInt (subType),
                                                           ByteOrder::bigEndianInt (manufacturer),
                                                           0,
                                                           0 };
                    AudioComponentRegister (&desc, CFSTR ("JUCE: Fake Audio Unit"), 1, create);
                }

                return true;
            });

            PluginDescription description;
            description.pluginFormatName = "AudioUnit";
            description.fileOrIdentifier = String ("AudioUnit:Effects/aufx,") + (publishesParametersLate ? lateSubType : earlySubType) + "," + manufacturer;

            AudioUnitPluginFormat format;
            String error;
            return format.createInstanceFromDescription (description, 44100.0, 512, error);
        }

    private:
        static constexpr char manufacturer[] { "JcTs" };
        static constexpr char earlySubType[] { "FkEr" };
        static constexpr char lateSubType[] { "FkLt" };

        static AudioComponentPlugInInterface* create (const AudioComponentDescription* desc)
        {
            auto* result = new FakeAudioUnit;
            result->publishesParametersLate = desc->componentSubType == ByteOrder::bigEndianInt (lateSubType);
            return &result->plugInInterface;
        }

        static FakeAudioUnit& get (void* self)
        {
            // The interface is the first member, so both have the same address
            return *static_cast<FakeAudioUnit*> (self);
        }

        static OSStatus open (void*, AudioComponentInstance)    { return noErr; }
        static OSStatus close (void* self)                      { delete &get (self); return noErr; }
        static OSStatus initialise (void* self)                 { get (self).initialised = true;  return noErr; }
        static OSStatus uninitialise (void* self)               { get (self).initialised = false; return noErr; }

        static OSStatus addPropertyListener (void*, AudioUnitPropertyID, AudioUnitPropertyListenerProc, void*)
        {
            return noErr;
        }

        static OSStatus removePropertyListener (void*, AudioUnitPropertyID, AudioUnitPropertyListenerProc, void*)
        {
            return noErr;
        }

        static OSStatus getParameter (void* self, AudioUnitParameterID, AudioUnitScope, AudioUnitElement, AudioUnitParameterValue* value)
        {
            *value = get (self).value;
            return noErr;
        }

        static OSStatus setParameter (void* self, AudioUnitParameterID, AudioUnitScope, AudioUnitElement, AudioUnitParameterValue value, UInt32)
        {
            get (self).value = value;
            return noErr;
        }

        static OSStatus getPropertyInfo (void* self, AudioUnitPropertyID property, AudioUnitScope, AudioUnitElement, UInt32* size, Boolean* writable)
        {
            const auto setResult = [&] (size_t propertySize, bool isWritable)
            {
                if (size != nullptr)
                    *size = (UInt32) propertySize;

                if (writable != nullptr)
                    *writable = isWritable;

                return noErr;
            };

            switch (property)
            {
                case kAudioUnitProperty_ElementCount:   return setResult (sizeof (UInt32), false);
                case kAudioUnitProperty_ParameterInfo:  return setResult (sizeof (AudioUnitParameterInfo), false);
                case kAudioUnitProperty_ClassInfo:      return setResult (sizeof (CFPropertyListRef), true);

                case kAudioUnitProperty_ParameterList:
                    if (get (self).publishesParametersLate && ! get (self).initialised)
                        return kAudioUnitErr_Uninitialized;

                    return setResult (sizeof (AudioUnitParameterID), false);

                default: break;
            }

            return kAudioUnitErr_InvalidProperty;
        }

        static OSStatus getProperty (void* self, AudioUnitPropertyID property, AudioUnitScope scope, AudioUnitElement element, void* data, UInt32* size)
        {
            if (const auto status = getPropertyInfo (self, property, scope, element, size, nullptr); status != noErr)
                return status;

            switch (property)
            {
                case kAudioUnitProperty_ElementCount:
                    *static_cast<UInt32*> (data) = 0;
                    return noErr;

                case kAudioUnitProperty_ParameterList:
                    *static_cast<AudioUnitParameterID*> (data) = paramID;
                    return noErr;

                case kAudioUnitProperty_ParameterInfo:
                {
                    AudioUnitParameterInfo info{};
                    info.flags = kAudioUnitParameterFlag_HasCFNameString | kAudioUnitParameterFlag_IsReadable | kAudioUnitParameterFlag_IsWritable;
                    info.cfNameString = CFSTR ("Fake Parameter");
                    info.unit = kAudioUnitParameterUnit_Generic;
                    info.maxValue = 1.0f;
                    info.defaultValue = defaultValue;
                    *static_cast<AudioUnitParameterInfo*> (data) = info;
                    return noErr;
                }

                case kAudioUnitProperty_ClassInfo:
                {
                    const CFUniquePtr<CFNumberRef> number { CFNumberCreate (nullptr, kCFNumberFloat32Type, &get (self).value) };
                    const void* key = CFSTR ("value");
                    const void* value = number.get();
                    *static_cast<CFPropertyListRef*> (data) = CFDictionaryCreate (nullptr, &key, &value, 1,
                                                                                  &kCFTypeDictionaryKeyCallBacks,
                                                                                  &kCFTypeDictionaryValueCallBacks);
                    return noErr;
                }

                default: break;
            }

            return kAudioUnitErr_InvalidProperty;
        }

        static OSStatus setProperty (void* self, AudioUnitPropertyID property, AudioUnitScope, AudioUnitElement, const void* data, UInt32)
        {
            if (property != kAudioUnitProperty_ClassInfo)
                return kAudioUnitErr_InvalidProperty;

            const auto state = *static_cast<const CFDictionaryRef*> (data);
            const auto number = static_cast<CFNumberRef> (CFDictionaryGetValue (state, CFSTR ("value")));
            CFNumberGetValue (number, kCFNumberFloat32Type, &get (self).value);
            return noErr;
        }

        static AudioComponentMethod lookup (SInt16 selector)
        {
            switch (selector)
            {
                case kAudioUnitInitializeSelect:                            return (AudioComponentMethod) initialise;
                case kAudioUnitUninitializeSelect:                          return (AudioComponentMethod) uninitialise;
                case kAudioUnitGetPropertyInfoSelect:                       return (AudioComponentMethod) getPropertyInfo;
                case kAudioUnitGetPropertySelect:                           return (AudioComponentMethod) getProperty;
                case kAudioUnitSetPropertySelect:                           return (AudioComponentMethod) setProperty;
                case kAudioUnitAddPropertyListenerSelect:                   return (AudioComponentMethod) addPropertyListener;
                case kAudioUnitRemovePropertyListenerWithUserDataSelect:    return (AudioComponentMethod) removePropertyListener;
                case kAudioUnitGetParameterSelect:                          return (AudioComponentMethod) getParameter;
                case kAudioUnitSetParameterSelect:                          return (AudioComponentMethod) setParameter;
                default: break;
            }

            return nullptr;
        }

        AudioComponentPlugInInterface plugInInterface { open, close, lookup, nullptr };
        AudioUnitParameterValue value = defaultValue;
        bool initialised = false, publishesParametersLate = false;
    };

    using ParameterChange = std::variant<float, bool>;

    struct ParameterEventRecorder final : public AudioProcessorListener
    {
        void audioProcessorParameterChanged (AudioProcessor*, int, float value) override        { events.add (value); }
        void audioProcessorChanged (AudioProcessor*, const ChangeDetails&) override             {}
        void audioProcessorParameterChangeGestureBegin (AudioProcessor*, int) override          { events.add (false); }
        void audioProcessorParameterChangeGestureEnd (AudioProcessor*, int) override            { events.add (true); }

        Array<ParameterChange> events;
    };

    void runHostedParameterTests()
    {
        // The plug-in's notifications are delivered by the main run loop, which the tests can only
        // run from the main thread.
        if (CFRunLoopGetCurrent() != CFRunLoopGetMain())
        {
            logMessage ("Skipping the hosted parameter tests, because they must run on the main thread");
            return;
        }

        const ScopedJuceInitialiser_GUI scopedJuceInitialiser;

        for (const auto late : { false, true })
        {
            const String suffix = late ? " (parameters published after initialisation)"
                                       : " (parameters published on creation)";

            testCase ("Changes made by the plug-in reach the host" + suffix, [&]
            {
                auto instance = FakeAudioUnit::createInstance (late);
                expect (instance != nullptr);

                if (instance == nullptr)
                    return;

                expectEquals (instance->getParameters().size(), late ? 0 : 1);
                instance->prepareToPlay (44100.0, 512);
                expectEquals (instance->getParameters().size(), 1);

                ParameterEventRecorder recorder;
                instance->addListener (&recorder);

                AudioUnitEvent event{};
                event.mArgument.mParameter = { getAudioUnit (*instance), FakeAudioUnit::paramID, kAudioUnitScope_Global, 0 };

                event.mEventType = kAudioUnitEvent_BeginParameterChangeGesture;
                AUEventListenerNotify (nullptr, nullptr, &event);

                AUParameterSet (nullptr, nullptr, &event.mArgument.mParameter, 0.25f, 0);

                event.mEventType = kAudioUnitEvent_EndParameterChangeGesture;
                AUEventListenerNotify (nullptr, nullptr, &event);

                const auto timeout = Time::getMillisecondCounter() + 2000;

                while (! recorder.events.contains (true) && Time::getMillisecondCounter() < timeout)
                    CFRunLoopRunInMode (kCFRunLoopDefaultMode, 0.01, true);

                instance->removeListener (&recorder);

                expect (recorder.events == Array<ParameterChange> { false, 0.25f, true });

                if (auto* param = instance->getParameters().getFirst())
                    expectEquals (param->getValue(), 0.25f);
            });

            testCase ("State restored before prepareToPlay is reflected by the host" + suffix, [&]
            {
                auto source = FakeAudioUnit::createInstance (late);
                auto instance = FakeAudioUnit::createInstance (late);
                expect (source != nullptr && instance != nullptr);

                if (source == nullptr || instance == nullptr)
                    return;

                AudioUnitSetParameter (getAudioUnit (*source), FakeAudioUnit::paramID, kAudioUnitScope_Global, 0, 0.25f, 0);

                MemoryBlock state;
                source->getStateInformation (state);

                instance->setStateInformation (state.getData(), (int) state.getSize());
                instance->prepareToPlay (44100.0, 512);

                expectEquals (instance->getParameters().size(), 1);

                if (auto* param = instance->getParameters().getFirst())
                    expectEquals (param->getValue(), 0.25f);
            });
        }
    }

    static AudioUnit getAudioUnit (AudioPluginInstance& instance)
    {
        return instance.getAudioUnitClient()->getAudioUnitHandle();
    }

    //==============================================================================
    struct MockAudioProcessor : public AudioProcessor
    {
        using AudioProcessor::AudioProcessor;

        const String getName() const override                         { return "Basic Processor"; }
        double getTailLengthSeconds() const override                  { return {}; }
        bool acceptsMidi() const override                             { return {}; }
        bool producesMidi() const override                            { return {}; }
        AudioProcessorEditor* createEditor() override                 { return {}; }
        bool hasEditor() const override                               { return {}; }
        int getNumPrograms() override                                 { return 1; }
        int getCurrentProgram() override                              { return {}; }
        void setCurrentProgram (int) override                         {}
        const String getProgramName (int) override                    { return {}; }
        void changeProgramName (int, const String&) override          {}
        void getStateInformation (MemoryBlock&) override              {}
        void setStateInformation (const void*, int) override          {}
        void prepareToPlay (double, int) override                     {}
        void releaseResources() override                              {}
        bool supportsDoublePrecisionProcessing() const override       { return {}; }
        bool isMidiEffect() const override                            { return {}; }
        void reset() override                                         {}
        void setNonRealtime (bool) noexcept override                  {}
        void processBlock (AudioBuffer<float>&, MidiBuffer&) override {}
        using AudioProcessor::processBlock;
    };
};

static AudioUnitPluginFormatTests auPluginFormatTests;

} // namespace juce
