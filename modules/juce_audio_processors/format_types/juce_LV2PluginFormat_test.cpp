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

#include <juce_audio_processors_headless/format_types/juce_LV2Common.h>

namespace juce
{

class LV2PluginFormatTests final : public UnitTest
{
public:
    LV2PluginFormatTests()
        : UnitTest ("LV2 Hosting", UnitTestCategories::audioProcessors)
    {
    }

    void runTest() override
    {
        using namespace lv2_shared;
        using namespace lv2_host;

        testCase ("ChannelMapping for well-ordered stereo buses does no mapping", [&]
        {
            const AudioProcessor::BusesLayout host { { AudioChannelSet::stereo() }, { AudioChannelSet::stereo() } };
            const ParsedBuses client { { ParsedGroup { "a", { SinglePortInfo { 0, AudioChannelSet::left,  false },
                                                              SinglePortInfo { 1, AudioChannelSet::right, false } } } },
                                       { ParsedGroup { "b", { SinglePortInfo { 2, AudioChannelSet::left,  false },
                                                              SinglePortInfo { 3, AudioChannelSet::right, false } } } } };
            const PortToAudioBufferMap map { host, client };

            expect (map.getChannelForPort (0) == 0);
            expect (map.getChannelForPort (1) == 1);

            expect (map.getChannelForPort (2) == 0);
            expect (map.getChannelForPort (3) == 1);

            expect (map.getChannelForPort (4) == -1);
        });

        testCase ("ChannelMapping for layout with backwards ports is converted to JUCE order", [&]
        {
            const AudioProcessor::BusesLayout host { { AudioChannelSet::stereo() }, { AudioChannelSet::stereo() } };
            const ParsedBuses client { { ParsedGroup { "a", { SinglePortInfo { 0, AudioChannelSet::right, false },
                                                              SinglePortInfo { 1, AudioChannelSet::left,  false } } } },
                                       { ParsedGroup { "b", { SinglePortInfo { 2, AudioChannelSet::right, false },
                                                              SinglePortInfo { 3, AudioChannelSet::left,  false } } } } };
            const PortToAudioBufferMap map { host, client };

            expect (map.getChannelForPort (0) == 1);
            expect (map.getChannelForPort (1) == 0);

            expect (map.getChannelForPort (2) == 1);
            expect (map.getChannelForPort (3) == 0);

            expect (map.getChannelForPort (4) == -1);
        });

        testCase ("ChannelMapping for layout with multiple buses works as expected", [&]
        {
            const AudioProcessor::BusesLayout host { { AudioChannelSet::create5point1(), AudioChannelSet::mono() },
                                                     { AudioChannelSet::mono(), AudioChannelSet::createLCRS(), AudioChannelSet::stereo() } };
            const ParsedBuses client { { ParsedGroup { "a", { SinglePortInfo {  0, AudioChannelSet::right,         false },
                                                              SinglePortInfo {  1, AudioChannelSet::left,          false },
                                                              SinglePortInfo {  2, AudioChannelSet::LFE,           false },
                                                              SinglePortInfo {  3, AudioChannelSet::centre,        false },
                                                              SinglePortInfo {  4, AudioChannelSet::rightSurround, false },
                                                              SinglePortInfo {  5, AudioChannelSet::leftSurround,  false } } },
                                         ParsedGroup { "b", { SinglePortInfo {  6, AudioChannelSet::centre,        false } } } },
                                       { ParsedGroup { "c", { SinglePortInfo {  7, AudioChannelSet::centre,        false } } },
                                         ParsedGroup { "d", { SinglePortInfo {  8, AudioChannelSet::surround,      false },
                                                              SinglePortInfo {  9, AudioChannelSet::centre,        false },
                                                              SinglePortInfo { 10, AudioChannelSet::right,         false },
                                                              SinglePortInfo { 11, AudioChannelSet::left,          false } } },
                                         ParsedGroup { "e", { SinglePortInfo { 12, AudioChannelSet::left,          false },
                                                              SinglePortInfo { 13, AudioChannelSet::right,         false } } } } };
            const PortToAudioBufferMap map { host, client };

            expect (map.getChannelForPort ( 0) ==  1);
            expect (map.getChannelForPort ( 1) ==  0);
            expect (map.getChannelForPort ( 2) ==  3);
            expect (map.getChannelForPort ( 3) ==  2);
            expect (map.getChannelForPort ( 4) ==  5);
            expect (map.getChannelForPort ( 5) ==  4);
            expect (map.getChannelForPort ( 6) ==  6);

            expect (map.getChannelForPort ( 7) ==  0);
            expect (map.getChannelForPort ( 8) ==  4);
            expect (map.getChannelForPort ( 9) ==  3);
            expect (map.getChannelForPort (10) ==  2);
            expect (map.getChannelForPort (11) ==  1);
            expect (map.getChannelForPort (12) ==  5);
            expect (map.getChannelForPort (13) ==  6);

            expect (map.getChannelForPort (14) == -1);
        });

        testCase ("Optional client buses may correspond to a disabled host bus", [&]
        {
            const ParsedBuses client { { ParsedGroup { "a", { SinglePortInfo {  0, AudioChannelSet::right,         true },
                                                              SinglePortInfo {  1, AudioChannelSet::left,          true },
                                                              SinglePortInfo {  2, AudioChannelSet::LFE,           true },
                                                              SinglePortInfo {  3, AudioChannelSet::centre,        true },
                                                              SinglePortInfo {  4, AudioChannelSet::rightSurround, true },
                                                              SinglePortInfo {  5, AudioChannelSet::leftSurround,  true } } },
                                         ParsedGroup { "b", { SinglePortInfo {  6, AudioChannelSet::centre,        true } } } },
                                       { ParsedGroup { "c", { SinglePortInfo {  7, AudioChannelSet::centre,        true } } },
                                         ParsedGroup { "d", { SinglePortInfo {  8, AudioChannelSet::surround,      true },
                                                              SinglePortInfo {  9, AudioChannelSet::centre,        true },
                                                              SinglePortInfo { 10, AudioChannelSet::right,         true },
                                                              SinglePortInfo { 11, AudioChannelSet::left,          true } } },
                                         ParsedGroup { "e", { SinglePortInfo { 12, AudioChannelSet::left,          true },
                                                              SinglePortInfo { 13, AudioChannelSet::right,         true } } } } };

            const PortToAudioBufferMap mapA { AudioProcessor::BusesLayout { { AudioChannelSet::disabled(), AudioChannelSet::mono() },
                                                                            { AudioChannelSet::mono(), AudioChannelSet::disabled(), AudioChannelSet::stereo() } },
                                              client };

            expect (mapA.getChannelForPort ( 0) == -1);
            expect (mapA.getChannelForPort ( 1) == -1);
            expect (mapA.getChannelForPort ( 2) == -1);
            expect (mapA.getChannelForPort ( 3) == -1);
            expect (mapA.getChannelForPort ( 4) == -1);
            expect (mapA.getChannelForPort ( 5) == -1);
            expect (mapA.getChannelForPort ( 6) ==  0);

            expect (mapA.getChannelForPort ( 7) ==  0);
            expect (mapA.getChannelForPort ( 8) == -1);
            expect (mapA.getChannelForPort ( 9) == -1);
            expect (mapA.getChannelForPort (10) == -1);
            expect (mapA.getChannelForPort (11) == -1);
            expect (mapA.getChannelForPort (12) ==  1);
            expect (mapA.getChannelForPort (13) ==  2);

            expect (mapA.getChannelForPort (14) == -1);

            const PortToAudioBufferMap mapB { AudioProcessor::BusesLayout { { AudioChannelSet::create5point1(), AudioChannelSet::disabled() },
                                                                            { AudioChannelSet::disabled(), AudioChannelSet::disabled(), AudioChannelSet::stereo() } },
                                              client };

            expect (mapB.getChannelForPort ( 0) ==  1);
            expect (mapB.getChannelForPort ( 1) ==  0);
            expect (mapB.getChannelForPort ( 2) ==  3);
            expect (mapB.getChannelForPort ( 3) ==  2);
            expect (mapB.getChannelForPort ( 4) ==  5);
            expect (mapB.getChannelForPort ( 5) ==  4);
            expect (mapB.getChannelForPort ( 6) == -1);

            expect (mapB.getChannelForPort ( 7) == -1);
            expect (mapB.getChannelForPort ( 8) == -1);
            expect (mapB.getChannelForPort ( 9) == -1);
            expect (mapB.getChannelForPort (10) == -1);
            expect (mapB.getChannelForPort (11) == -1);
            expect (mapB.getChannelForPort (12) ==  0);
            expect (mapB.getChannelForPort (13) ==  1);

            expect (mapB.getChannelForPort (14) == -1);
        });

        testCase ("A plugin with only grouped ports will have the same number of buses as groups", [&]
        {
            const auto parsed = findStableBusOrder ("foo",
                                                    { { "sidechain", { SinglePortInfo { 0, AudioChannelSet::left,   false },
                                                                       SinglePortInfo { 1, AudioChannelSet::right,  false } } },
                                                      { "foo",       { SinglePortInfo { 2, AudioChannelSet::centre, false } } } },
                                                    {});
            expect (parsed.size() == 2);

            expect (parsed[0].uid == "foo");       // The main bus should always be first
            expect (parsed[0].info.size() == 1);

            expect (parsed[1].uid == "sidechain");
            expect (parsed[1].info.size() == 2);
        });

        testCase ("A plugin with grouped and ungrouped ports will add a bus for each ungrouped port", [&]
        {
            const auto parsed = findStableBusOrder ("foo",
                                                    { { "sidechain", { SinglePortInfo { 0, AudioChannelSet::left,   false },
                                                                       SinglePortInfo { 1, AudioChannelSet::right,  false } } },
                                                      { "foo",       { SinglePortInfo { 2, AudioChannelSet::centre, false } } } },
                                                    { SinglePortInfo { 3, AudioChannelSet::leftSurround,  false },
                                                      SinglePortInfo { 4, AudioChannelSet::centre,        true },
                                                      SinglePortInfo { 5, AudioChannelSet::rightSurround, false } });
            expect (parsed.size() == 5);

            expect (parsed[0].uid == "foo");       // The main bus should always be first
            expect (parsed[0].info.size() == 1);

            expect (parsed[1].uid == "sidechain");
            expect (parsed[1].info.size() == 2);

            expect (parsed[2].uid == "");
            expect (parsed[2].info.size() == 1);

            expect (parsed[3].uid == "");
            expect (parsed[3].info.size() == 1);

            expect (parsed[4].uid == "");
            expect (parsed[4].info.size() == 1);
        });

        testCase ("A plugin with only ungrouped, required ports will have a single bus", [&]
        {
            const auto parsed = findStableBusOrder ("foo",
                                                    {},
                                                    { SinglePortInfo { 0, AudioChannelSet::leftSurround,  false },
                                                      SinglePortInfo { 1, AudioChannelSet::rightSurround, false },
                                                      SinglePortInfo { 2, AudioChannelSet::left,          false },
                                                      SinglePortInfo { 3, AudioChannelSet::right,         false } });

            expect (parsed == std::vector<ParsedGroup> { { "", { SinglePortInfo { 0, AudioChannelSet::leftSurround,  false },
                                                                 SinglePortInfo { 1, AudioChannelSet::rightSurround, false },
                                                                 SinglePortInfo { 2, AudioChannelSet::left,          false },
                                                                 SinglePortInfo { 3, AudioChannelSet::right,         false } } } });
        });

        testCase ("A plugin with only ungrouped, optional ports will have a bus per port", [&]
        {
            const auto parsed = findStableBusOrder ("foo",
                                                    {},
                                                    { SinglePortInfo { 0, AudioChannelSet::leftSurround,  true },
                                                      SinglePortInfo { 1, AudioChannelSet::rightSurround, true },
                                                      SinglePortInfo { 2, AudioChannelSet::left,          true },
                                                      SinglePortInfo { 3, AudioChannelSet::right,         true } });

            expect (parsed == std::vector<ParsedGroup> { { "", { SinglePortInfo { 0, AudioChannelSet::leftSurround,  true } } },
                                                         { "", { SinglePortInfo { 1, AudioChannelSet::rightSurround, true } } },
                                                         { "", { SinglePortInfo { 2, AudioChannelSet::left,          true } } },
                                                         { "", { SinglePortInfo { 3, AudioChannelSet::right,         true } } } });
        });

        testCase ("A plugin with a mix of required and optional ports will have the required ports grouped together on a single bus", [&]
        {
            const auto parsed = findStableBusOrder ("foo",
                                                    {},
                                                    { SinglePortInfo { 0, AudioChannelSet::leftSurround,  true },
                                                      SinglePortInfo { 1, AudioChannelSet::rightSurround, false },
                                                      SinglePortInfo { 2, AudioChannelSet::left,          true },
                                                      SinglePortInfo { 3, AudioChannelSet::right,         false } });

            expect (parsed == std::vector<ParsedGroup> { { "", { SinglePortInfo { 1, AudioChannelSet::rightSurround, false },
                                                                 SinglePortInfo { 3, AudioChannelSet::right,         false } } },
                                                         { "", { SinglePortInfo { 0, AudioChannelSet::leftSurround,  true } } },
                                                         { "", { SinglePortInfo { 2, AudioChannelSet::left,          true } } } });
        });

        testCase ("SequenceIterator stops at an event that extends past the end of the sequence", [&]
        {
            struct Event
            {
                LV2_Atom_Event header;
                uint8_t data[8];
            };

            struct Sequence
            {
                LV2_Atom_Sequence header;
                Event events[2];
            };

            const auto dataSize = (uint32_t) sizeof (Event::data);
            const auto fullSize = (uint32_t) (sizeof (LV2_Atom_Sequence_Body) + sizeof (Sequence::events));

            const auto countEvents = [&] (uint32_t sequenceSize, uint32_t lastEventSize)
            {
                Sequence sequence{};
                sequence.header.atom.size = sequenceSize;
                sequence.events[0].header.body.size = dataSize;
                sequence.events[1].header.body.size = lastEventSize;

                return (int) std::distance (SequenceIterator { SequenceWithSize { &sequence.header } }, SequenceIterator{});
            };

            expectEquals (countEvents (fullSize, 0), 2);
            expectEquals (countEvents (fullSize, dataSize), 2);
            expectEquals (countEvents (fullSize, dataSize + 1), 1);
            expectEquals (countEvents (fullSize - 1, dataSize), 1);
            expectEquals (countEvents (fullSize - dataSize - 1, 0), 1);
            expectEquals (countEvents ((uint32_t) sizeof (LV2_Atom_Sequence_Body), 0), 0);
        });

        testCase ("arePropertiesWithinObject rejects a property that extends past the end of the object", [&]
        {
            struct Property
            {
                LV2_Atom_Property_Body header;
                uint8_t value[8];
            };

            struct Object
            {
                LV2_Atom_Object header;
                Property properties[2];
            };

            const auto valueCapacity = (uint32_t) sizeof (Property::value);
            const auto emptySize = (uint32_t) sizeof (LV2_Atom_Object_Body);
            const auto fullSize = (uint32_t) (emptySize + sizeof (Object::properties));

            const auto isValid = [&] (uint32_t objectSize, uint32_t lastValueSize)
            {
                Object object{};
                object.header.atom.size = objectSize;
                object.properties[0].header.value.size = valueCapacity;
                object.properties[1].header.value.size = lastValueSize;

                return arePropertiesWithinObject (&object.header);
            };

            // Adding the size of the property header to this value overflows 32 bits
            const auto wrappingValueSize = std::numeric_limits<uint32_t>::max() - (uint32_t) sizeof (LV2_Atom_Property_Body) + 1;

            expect (isValid (emptySize, 0));
            expect (isValid (fullSize - valueCapacity, 0));
            expect (isValid (fullSize, valueCapacity));
            expect (! isValid (emptySize - 1, 0));
            expect (! isValid (fullSize, 0));
            expect (! isValid (fullSize, valueCapacity + 1));
            expect (! isValid (fullSize - 1, valueCapacity));
            expect (! isValid (fullSize - valueCapacity - 1, 0));
            expect (! isValid (fullSize, wrappingValueSize));
        });

        testCase ("All scheduled work is completed before teardown or changing realtime mode", [&]
        {
            struct PluginData
            {
                LV2_Worker_Status work (LV2_Worker_Respond_Function respond, LV2_Worker_Respond_Handle target, uint32 size, const void* data)
                {
                    if (workImpl != nullptr)
                        return workImpl (respond, target, size, data);

                    return LV2_WORKER_SUCCESS;
                }

                LV2_Worker_Status workResponse (uint32 size, const void* data)
                {
                    if (workResponseImpl != nullptr)
                        return workResponseImpl (size, data);

                    return LV2_WORKER_SUCCESS;
                }

                LV2_Worker_Status endRun()
                {
                    if (endRunImpl != nullptr)
                        return endRunImpl();

                    return LV2_WORKER_SUCCESS;
                }

                std::function<LV2_Worker_Status (LV2_Worker_Respond_Function, LV2_Worker_Respond_Handle, uint32, const void*)> workImpl;
                std::function<LV2_Worker_Status (uint32, const void*)> workResponseImpl;
                std::function<LV2_Worker_Status()> endRunImpl;

                static LV2_Worker_Status work (LV2_Handle x,
                                               LV2_Worker_Respond_Function respond,
                                               LV2_Worker_Respond_Handle target,
                                               uint32_t size,
                                               const void* data)
                {
                    return static_cast<PluginData*> (x)->work (respond, target, size, data);
                }

                static LV2_Worker_Status workResponse (LV2_Handle x, uint32_t size, const void* data)
                {
                    return static_cast<PluginData*> (x)->workResponse (size, data);
                }

                static LV2_Worker_Status endRun (LV2_Handle x)
                {
                    return static_cast<PluginData*> (x)->endRun();
                }

                LV2_Worker_Interface worker { work, workResponse, endRun };
            };

            struct MockWorkSubmitter
            {
                std::unique_ptr<PluginData> pluginData = std::make_unique<PluginData>();
                WorkScheduler scheduler { pluginData.get(), &pluginData->worker };

                LV2_Worker_Status schedule (uint32_t size, const void* data)
                {
                    return scheduler.scheduleWork (size, data);
                }
            };

            std::mutex mutex;
            std::map<MockWorkSubmitter*, int> workDone;
            int numResponses = 0, numEndRuns = 0;
            int* workDoneForC = nullptr;

            MockWorkSubmitter a, b;

            {
                MockWorkSubmitter c;

                for (auto* mock : { &a, &b, &c })
                {
                    mock->pluginData->workImpl = [&mutex, &workDone, mock] (auto respond, auto target, auto, const auto* data)
                    {
                        {
                            const std::scoped_lock lock { mutex };
                            ++workDone[mock];
                        }

                        const auto millis = *unalignedPointerCast<const uint32_t*> (data);
                        std::this_thread::sleep_for (std::chrono::milliseconds (millis));
                        return respond (target, 0, nullptr);
                    };

                    mock->pluginData->workResponseImpl = [&] (auto, const auto*)
                    {
                        numResponses += 1;
                        return LV2_WORKER_SUCCESS;
                    };

                    mock->pluginData->endRunImpl = [&]
                    {
                        ++numEndRuns;
                        return LV2_WORKER_SUCCESS;
                    };
                }

                std::ignore = std::async (std::launch::async, [&]
                {
                    uint32_t millis = 50;
                    a.schedule (sizeof (millis), &millis);

                    millis = 100;
                    b.schedule (sizeof (millis), &millis);

                    millis = 50;
                    c.schedule (sizeof (millis), &millis);
                });

                c.scheduler.setNonRealtime (true);

                {
                    const std::scoped_lock lock { mutex };
                    workDoneForC = &workDone[&c];
                    expect (*workDoneForC == 1);
                }

                expect (numResponses == 0);
                expect (numEndRuns == 0);

                bool calledOnThisThread = false;

                c.pluginData->workImpl = [&calledOnThisThread, tid = std::this_thread::get_id()] (auto respond, auto target, auto, const auto*)
                {
                    calledOnThisThread = std::this_thread::get_id() == tid;
                    return respond (target, 0, nullptr);
                };

                c.schedule (0, nullptr);

                expect (calledOnThisThread);

                c.pluginData->workImpl = [&mutex, &workDone, &c] (auto respond, auto target, auto, const auto*)
                {
                    std::this_thread::sleep_for (std::chrono::milliseconds (100));

                    {
                        const std::scoped_lock lock { mutex };
                        ++workDone[&c];
                    }

                    return respond (target, 0, nullptr);
                };

                c.scheduler.setNonRealtime (false);
                c.schedule (0, nullptr);
            }

            {
                const std::scoped_lock lock { mutex };
                expect (*workDoneForC == 2);
            }
            expect (numResponses == 0);
            expect (numEndRuns == 0);

            std::ignore = std::async (std::launch::async, [&]
            {
                a.scheduler.processResponses();
            });

            {
                const std::scoped_lock lock { mutex };
                expect (*workDoneForC == 2);
            }
            expect (numResponses == 1);
            expect (numEndRuns == 1);

            std::ignore = std::async (std::launch::async, [&]
            {
                b.scheduler.processResponses();
            });

            {
                const std::scoped_lock lock { mutex };
                expect (*workDoneForC == 2);
            }
            expect (numResponses == 2);
            expect (numEndRuns == 2);

            std::ignore = std::async (std::launch::async, [&]
            {
                a.scheduler.processResponses();
                b.scheduler.processResponses();
            });

            {
                const std::scoped_lock lock { mutex };
                expect (*workDoneForC == 2);
            }
            expect (numResponses == 2);
            expect (numEndRuns == 4, "end_run is called after processing responses, even if there are no new responses");
        });
    }
};

static LV2PluginFormatTests lv2PluginFormatTests;

} // namespace juce
