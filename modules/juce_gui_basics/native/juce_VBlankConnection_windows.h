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

class JUCE_API  VBlankConnection final
{
public:
    struct Impl;

    VBlankConnection (HWND windowHandle, std::function<void (double)> vblankThreadCallback);
    ~VBlankConnection();

    void displayMayHaveChanged();
    bool isOnDisplay() const;

private:
    std::unique_ptr<Impl> impl;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VBlankConnection)
    JUCE_DECLARE_NON_MOVEABLE (VBlankConnection)
};

class VBlankMessageThreadConnection final : private AsyncUpdater
{
public:
    VBlankMessageThreadConnection (HWND windowHandle, ComponentPeer::VBlankListener& listener);
    ~VBlankMessageThreadConnection() override;

    void displayMayHaveChanged();

private:
    class Coalescer;

    void handleAsyncUpdate() override;
    bool wasCalledForMessage (uint64 messageId) const;
    bool takePendingVBlank();
    void callListener (uint64 messageId);

    ComponentPeer::VBlankListener& messageThreadListener;
    std::atomic<double> lastTimestampSec { 0.0 };
    std::atomic<bool> vblankPending { false };
    uint64 lastMessageId = 0;

    VBlankConnection connection;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VBlankMessageThreadConnection)
    JUCE_DECLARE_NON_MOVEABLE (VBlankMessageThreadConnection)
};

} // namespace juce
