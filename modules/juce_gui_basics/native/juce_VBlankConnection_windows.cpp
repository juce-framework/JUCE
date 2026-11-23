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

struct VBlankConnection::Impl
{
    Impl (HWND windowHandle, std::function<void (double)> callback)
        : hwnd (windowHandle), vblankThreadCallback (std::move (callback)) {}

    const HWND hwnd;
    const std::function<void (double)> vblankThreadCallback;
};

static HMONITOR getMonitorFromOutput (ComSmartPtr<IDXGIOutput> output)
{
    if (output == nullptr)
        return nullptr;

    DXGI_OUTPUT_DESC desc = {};
    return (FAILED (output->GetDesc (&desc)) || ! desc.AttachedToDesktop)
               ? nullptr
               : desc.Monitor;
}

class VBlankSource final : private Thread
{
public:
    VBlankSource (ComSmartPtr<IDXGIOutput> out, HMONITOR mon)
        : Thread (SystemStats::getJUCEVersion() + ": VBlankThread"),
          output (out),
          monitor (mon),
          nominalPeriodMs (getNominalPeriodMs (mon))
    {
        startThread (Priority::highest);
    }

    ~VBlankSource() override
    {
        stopThread (-1);
    }

    bool updateMonitor()
    {
        if (output == nullptr)
            return false;

        monitor = getMonitorFromOutput (output);

        if (monitor == nullptr)
            return false;

        nominalPeriodMs = getNominalPeriodMs (monitor);
        return true;
    }

    HMONITOR getMonitor() const noexcept { return monitor; }

    void add    (VBlankConnection::Impl& connection) { connections.add    (connection); }
    void remove (VBlankConnection::Impl& connection) { connections.remove (connection); }

    bool contains (VBlankConnection::Impl& connection) const { return connections.contains (&connection); }
    bool isEmpty() const { return connections.isEmpty(); }

private:
    static double getNominalPeriodMs (HMONITOR monitor)
    {
        const auto displayFrequency = std::invoke ([&]
        {
            if (monitor == nullptr)
                return defaultDisplayFrequency;

            MONITORINFOEXW info = {};
            info.cbSize = sizeof (info);

            DEVMODEW mode = {};
            mode.dmSize = sizeof (mode);

            // A frequency of 0 or 1 means "hardware default", so can't be used
            if (GetMonitorInfoW (monitor, &info)
                && EnumDisplaySettingsW (info.szDevice, ENUM_CURRENT_SETTINGS, &mode)
                && mode.dmDisplayFrequency > 1)
            {
                return (double) mode.dmDisplayFrequency;
            }

            return defaultDisplayFrequency;
        });

        return 1000.0 / displayFrequency;
    }

    void run() override
    {
        while (! threadShouldExit())
        {
            const auto waitSucceeded = output != nullptr && output->WaitForVBlank() == S_OK;

            const auto period = nominalPeriodMs.load();
            const auto previous = lastVBlankEventMs;

            const auto eventTimeMs = std::invoke ([&]
            {
                // WaitForVBlank fails, or returns immediately, when the output can't be waited on:
                // in remote sessions, with the display powered off, and on some driver and OS
                // combinations even with a display attached. Rather than spinning, use a timer at
                // the display's nominal rate. DwmFlush() is not an alternative as it can block for
                // hundreds of milliseconds when the compositor is idle.
                const auto now = Time::getMillisecondCounterHiRes();

                if (waitSucceeded && period * 0.5 <= now - previous)
                    return now;

                // Each event is due one period after the previous event's time, not one period
                // after the thread woke up to deliver it. A sleep always overshoots a little, so
                // measuring from the wake-up time would add that overshoot to every period.
                // Stamping the event with the time it was due keeps the long-run rate exact as a
                // late wake-up just shortens the next sleep.
                const auto target = previous + period;

                // Restart the schedule if we're more than one period late.
                if (period <= now - target)
                    return now;

                sleepUntil (target);
                return target;
            });

            lastVBlankEventMs = eventTimeMs;
            connections.call ([&] (VBlankConnection::Impl& c) { c.vblankThreadCallback (eventTimeMs / 1000.0); });
        }
    }

    static void sleepUntil (double targetMs)
    {
        if (const auto remainingMs = targetMs - Time::getMillisecondCounterHiRes(); 0.0 < remainingMs)
            std::this_thread::sleep_for (std::chrono::duration<double, std::milli> { remainingMs });
    }

    //==============================================================================
    ComSmartPtr<IDXGIOutput> output;
    HMONITOR monitor = nullptr;
    ThreadSafeListenerList<VBlankConnection::Impl> connections;
    static constexpr auto defaultDisplayFrequency = 60.0;
    std::atomic<double> nominalPeriodMs { 1000.0 / defaultDisplayFrequency };
    double lastVBlankEventMs = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VBlankSource)
    JUCE_DECLARE_NON_MOVEABLE (VBlankSource)
};

//==============================================================================
class VBlankDispatcher final : public DeletedAtShutdown
{
public:
    void add (VBlankConnection::Impl& connection)
    {
        connections.push_back (&connection);
        attach (connection);
    }

    void remove (VBlankConnection::Impl& connection)
    {
        detach (connection);
        connections.erase (std::remove (connections.begin(), connections.end(), &connection),
                           connections.end());
    }

    void update (VBlankConnection::Impl& connection)
    {
        attach (connection);
    }

    bool isAttached (VBlankConnection::Impl& connection) const
    {
        return std::any_of (sources.begin(),
                            sources.end(),
                            [&] (const auto& source) { return source->contains (connection); });
    }

    void reconfigureDisplays()
    {
        directX->adapters.updateAdapters();

        sources.erase (std::remove_if (sources.begin(),
                                       sources.end(),
                                       [] (const auto& source) { return ! source->updateMonitor(); }),
                       sources.end());

        for (auto* connection : connections)
            attach (*connection);
    }

    JUCE_DECLARE_SINGLETON_SINGLETHREADED_INLINE (VBlankDispatcher, false)

private:
    //==============================================================================
    VBlankDispatcher()
    {
        reconfigureDisplays();
    }

    ~VBlankDispatcher() override
    {
        sources.clear();
        clearSingletonInstance();
    }

    VBlankSource* findOrCreateSource (HMONITOR monitor)
    {
        if (monitor == nullptr)
            return nullptr;

        for (auto& source : sources)
            if (source->getMonitor() == monitor)
                return source.get();

        for (const auto& adapter : directX->adapters.getAdapterArray())
        {
            for (UINT i = 0;; ++i)
            {
                ComSmartPtr<IDXGIOutput> output;

                if (FAILED (adapter->dxgiAdapter->EnumOutputs (i, output.resetAndGetPointerAddress())))
                    break;

                if (getMonitorFromOutput (output) != monitor)
                    continue;

                sources.push_back (std::make_unique<VBlankSource> (output, monitor));
                return sources.back().get();
            }
        }

        sources.push_back (std::make_unique<VBlankSource> (nullptr, monitor));
        return sources.back().get();
    }

    void attach (VBlankConnection::Impl& connection)
    {
        const auto monitor = MonitorFromWindow (connection.hwnd, MONITOR_DEFAULTTONULL);

        const auto current = std::find_if (sources.begin(),
                                           sources.end(),
                                           [&] (const auto& source) { return source->contains (connection); });

        if (current != sources.end() && (*current)->getMonitor() == monitor)
            return;

        detach (connection);

        if (auto* source = findOrCreateSource (monitor))
            source->add (connection);
    }

    void detach (VBlankConnection::Impl& connection)
    {
        for (auto it = sources.begin(); it != sources.end(); ++it)
        {
            if ((*it)->contains (connection))
            {
                (*it)->remove (connection);

                if ((*it)->isEmpty())
                    sources.erase (it);

                return;
            }
        }
    }

    //==============================================================================
    std::vector<std::unique_ptr<VBlankSource>> sources;
    std::vector<VBlankConnection::Impl*> connections;
    SharedResourcePointer<DirectX> directX;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VBlankDispatcher)
    JUCE_DECLARE_NON_MOVEABLE (VBlankDispatcher)
};

//==============================================================================
VBlankConnection::VBlankConnection (HWND windowHandle, std::function<void (double)> vblankThreadCallback)
    : impl (std::make_unique<Impl> (windowHandle, std::move (vblankThreadCallback)))
{
    JUCE_ASSERT_MESSAGE_MANAGER_IS_LOCKED

    // The connection needs a window to find its display, and has nothing to do without a callback
    jassert (impl->hwnd != nullptr && impl->vblankThreadCallback != nullptr);

    VBlankDispatcher::getInstance()->add (*impl);
}

VBlankConnection::~VBlankConnection()
{
    JUCE_ASSERT_MESSAGE_MANAGER_IS_LOCKED

    if (auto* dispatcher = VBlankDispatcher::getInstanceWithoutCreating())
        dispatcher->remove (*impl);
}

bool VBlankConnection::isOnDisplay() const
{
    JUCE_ASSERT_MESSAGE_MANAGER_IS_LOCKED

    if (auto* dispatcher = VBlankDispatcher::getInstanceWithoutCreating())
        return dispatcher->isAttached (*impl);

    return false;
}

void VBlankConnection::displayMayHaveChanged()
{
    JUCE_ASSERT_MESSAGE_MANAGER_IS_LOCKED

    if (auto* dispatcher = VBlankDispatcher::getInstanceWithoutCreating())
        dispatcher->update (*impl);
}

//==============================================================================
class VBlankMessageThreadConnection::Coalescer final : public DeletedAtShutdown
{
public:
    void add    (VBlankMessageThreadConnection& c) { connections.add    (c); }
    void remove (VBlankMessageThreadConnection& c) { connections.remove (c); }

    void callListenersWithPendingVBlanks()
    {
        ++messageId;

        auto anyCalled = true;

        while (anyCalled)
        {
            anyCalled = false;

            connections.call ([&] (VBlankMessageThreadConnection& c)
            {
                if (! c.wasCalledForMessage (messageId) && c.takePendingVBlank())
                {
                    c.callListener (messageId);
                    anyCalled = true;
                }
            });
        }

        // A listener that has been called may have had another vblank arrive since. That vblank
        // is dropped, along with the message posted for it. Posted messages are delivered before
        // input, so if the message stayed in the queue, listeners that take longer than a frame
        // would run back to back and input would never be handled.
        connections.call ([&] (VBlankMessageThreadConnection& c)
        {
            if (c.wasCalledForMessage (messageId))
                c.takePendingVBlank();
        });
    }

    JUCE_DECLARE_SINGLETON_SINGLETHREADED_INLINE (Coalescer, false)

private:
    Coalescer() = default;

    ~Coalescer() override
    {
        clearSingletonInstance();
    }

    ListenerList<VBlankMessageThreadConnection> connections;
    uint64 messageId = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Coalescer)
    JUCE_DECLARE_NON_MOVEABLE (Coalescer)
};

//==============================================================================
VBlankMessageThreadConnection::VBlankMessageThreadConnection (HWND windowHandle, ComponentPeer::VBlankListener& listener)
    : messageThreadListener (listener),
      connection (windowHandle, [this] (double timestampSec)
                                {
                                    lastTimestampSec = timestampSec;
                                    vblankPending = true;
                                    triggerAsyncUpdate();
                                })
{
    Coalescer::getInstance()->add (*this);
}

VBlankMessageThreadConnection::~VBlankMessageThreadConnection()
{
    JUCE_ASSERT_MESSAGE_MANAGER_IS_LOCKED

    if (auto* coalescer = Coalescer::getInstanceWithoutCreating())
        coalescer->remove (*this);
}

void VBlankMessageThreadConnection::displayMayHaveChanged()
{
    connection.displayMayHaveChanged();
}

void VBlankMessageThreadConnection::handleAsyncUpdate()
{
    if (auto* coalescer = Coalescer::getInstanceWithoutCreating())
        coalescer->callListenersWithPendingVBlanks();
}

bool VBlankMessageThreadConnection::wasCalledForMessage (uint64 messageId) const
{
    return lastMessageId == messageId;
}

bool VBlankMessageThreadConnection::takePendingVBlank()
{
    // The message posted for the vblank has nothing left to deliver once the vblank is taken
    cancelPendingUpdate();
    return vblankPending.exchange (false);
}

void VBlankMessageThreadConnection::callListener (uint64 messageId)
{
    lastMessageId = messageId;
    messageThreadListener.onVBlank (lastTimestampSec);
}

} // namespace juce
