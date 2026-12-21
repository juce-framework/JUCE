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

// Wayland is only considered for standalone processes. Individual peers may still use X11.
static bool isUsingWaylandBackend()
{
    return WaylandWindowSystem::shouldUseWaylandBackend()
        && WaylandWindowSystem::getInstance()->isWaylandAvailable();
}

static LinuxInputBackend getDefaultInputBackend()
{
    return isUsingWaylandBackend() ? LinuxInputBackend::wayland : LinuxInputBackend::x11;
}

// Process-wide input queries are answered by the backend whose window most recently gained the
// device, since the other backend's coordinates and button state do not apply to it.
static LinuxInputBackend getPointerBackend()
{
    return LinuxInputState::get().getPointerBackend().value_or (getDefaultInputBackend());
}

static LinuxInputBackend getKeyboardBackend()
{
    return LinuxInputState::get().getKeyboardBackend().value_or (getDefaultInputBackend());
}

//==============================================================================
static WaylandComponentPeer* findWaylandParent (const DesktopWindowOptions& options)
{
    if (auto* surface = options.getParentWaylandSurface())
    {
        auto* parent = WaylandComponentPeer::findPeer (static_cast<wl_surface*> (surface));

        // The parent surface has to belong to another JUCE window in this process. Pass the native
        // handle of that window's peer.
        jassert (parent != nullptr);
        return parent;
    }

    // A native parent given as a void* arrives as an X11 window handle, so it may be the wl_surface
    // of another JUCE window.
    return WaylandComponentPeer::findPeer (reinterpret_cast<wl_surface*> ((pointer_sized_uint) options.getParentX11Window()));
}

// A Wayland popup can only be placed relative to a Wayland window, and a Wayland window cannot be
// kept above an X11 one, so a window whose owner is an X11 window has to be an X11 window too.
static bool hasX11Owner (const Component& window, const DesktopWindowOptions& options)
{
    const auto getPeerOf = [] (Component* c) { return c != nullptr ? c->getPeer() : nullptr; };

    if (auto* associatedPeer = getPeerOf (options.getAssociatedComponent()))
        return ! isWaylandComponentPeer (associatedPeer);

    // Only a temporary window has to be placed relative to its owner, so no other window is given
    // a default owner.
    if ((options.getStyleFlags() & ComponentPeer::windowIsTemporary) == 0)
        return false;

    auto* ownerPeer = getPeerOf (findDefaultOwner (window, DefaultOwner::lastInputWindow));
    return ownerPeer != nullptr && ! isWaylandComponentPeer (ownerPeer);
}

// A window with a Wayland parent has to be a Wayland window, whatever its owner is
static bool needsX11Peer (bool canUseWayland, bool hasWaylandParent, bool hasX11ParentOrOwner)
{
    return ! canUseWayland || (! hasWaylandParent && hasX11ParentOrOwner);
}

ComponentPeer* Component::createNewPeer (const DesktopWindowOptions& options)
{
    const auto styleFlags = options.getStyleFlags();
    auto* associated = options.getAssociatedComponent();
    const auto x11Parent = (::Window) options.getParentX11Window();

    const auto canUseWayland = isUsingWaylandBackend() && (styleFlags & ComponentPeer::windowRequiresX11) == 0;
    auto* waylandParent = canUseWayland ? findWaylandParent (options) : nullptr;
    const auto hasX11ParentOrOwner = x11Parent != 0 || (canUseWayland && hasX11Owner (*this, options));

    if (needsX11Peer (canUseWayland, waylandParent != nullptr, hasX11ParentOrOwner))
        return new X11ComponentPeer (*this, styleFlags, associated, x11Parent);

    return new WaylandComponentPeer (*this, styleFlags, associated, waylandParent);
}

//==============================================================================
JUCE_API bool JUCE_CALLTYPE Process::isForegroundProcess()
{
    // Wayland has no concept of an active application, so keyboard focus stands in for it.
    // Windows attached to native X11 parents still report activity through the X11 flag.
    if (isUsingWaylandBackend())
        return WaylandWindowSystem::getInstance()->hasKeyboardFocus()
            || isX11ApplicationActive();

    return isX11ApplicationActive();
}

JUCE_API void JUCE_CALLTYPE Process::makeForegroundProcess()  {}
JUCE_API void JUCE_CALLTYPE Process::hide()                   {}

// A component embedded in another process's window, such as a plug-in editor hosted out of process,
// is in the foreground when that process has the input focus, even though this process may never
// receive it.
bool detail::WindowingHelpers::isEmbeddedInForegroundProcess (Component* c)
{
    if (c == nullptr)
        return false;

    auto* peer = c->getPeer();

    if (peer == nullptr)
        return true;

    auto* x11Peer = dynamic_cast<X11ComponentPeer*> (peer);

    if (x11Peer == nullptr || x11Peer->getParentWindow() == 0)
        return false;

    return XWindowSystem::getInstance()->isWindowOfFocusedClient (x11Peer->getParentWindow());
}

//==============================================================================
static void setBoundsKeepingFullScreenState (Component& comp, Rectangle<int> bounds)
{
    // If the state is cleared, even briefly, the window's bounds from before it was full screen are lost
    if (auto* peer = comp.getPeer(); peer != nullptr && peer->isFullScreen())
        peer->setBounds (detail::ScalingHelpers::scaledScreenPosToUnscaled (comp, bounds), true);
    else
        comp.setBounds (bounds);
}

void Desktop::setKioskComponent (Component* comp, bool enableOrDisable, bool)
{
    // A Wayland client cannot position or size a toplevel.
    // Kiosk mode has to ask the compositor for fullscreen.
    if (auto* peer = comp->getPeer(); isWaylandComponentPeer (peer))
    {
        peer->setFullScreen (enableOrDisable);
        return;
    }

    const auto setFullScreenState = [&]
    {
        if (auto* peer = comp->getPeer())
            XWindowSystem::getInstance()->setFullScreenState (*peer, enableOrDisable);
    };

    // The window manager restores the bounds that the window had when the state was added. Bounds that
    // are requested after the state is removed can lose the height of a title bar that is being restored.
    if (enableOrDisable)
    {
        setFullScreenState();
        setBoundsKeepingFullScreenState (*comp, getDisplays().getDisplayForRect (comp->getScreenBounds())->logicalBounds.getSmallestIntegerContainer());
        return;
    }

    // A full-screen window that already covered the display keeps the state. The window manager may
    // have set it before kiosk mode, and would restore the bounds from before the window was full screen.
    const auto* peer = comp->getPeer();
    const auto keepsState = peer != nullptr && peer->isFullScreen() && comp->getBounds() == kioskComponentOriginalBounds;

    setBoundsKeepingFullScreenState (*comp, kioskComponentOriginalBounds);

    if (! keepsState)
        setFullScreenState();
}

void Displays::findDisplays (const Desktop& desktop)
{
    const auto registerForChanges = [] (auto& backend)
    {
        // The callback re-enters findDisplays() through refresh(), so register it only once.
        if (! backend.hasDisplaysChangedCallback())
            backend.setDisplaysChangedCallback ([]
            {
                if (auto* currentDesktop = Desktop::getInstanceWithoutCreating())
                    currentDesktop->displays->refresh();
            });
    };

    if (isUsingWaylandBackend())
    {
        auto* windowSystem = WaylandWindowSystem::getInstance();
        registerForChanges (*windowSystem);
        displays = windowSystem->findDisplays (desktop.getGlobalScaleFactor());
        return;
    }

    if (auto* windowSystem = XWindowSystem::getInstance(); windowSystem->getDisplay() != nullptr)
    {
        registerForChanges (*windowSystem);
        displays = windowSystem->findDisplays (desktop.getGlobalScaleFactor());

        if (! displays.isEmpty())
            updateToLogical();
    }
}

bool Desktop::canUseSemiTransparentWindows() noexcept
{
    if (isUsingWaylandBackend())
        return true;

    return XWindowSystem::getInstance()->canUseSemiTransparentWindows();
}

class Desktop::NativeDarkModeChangeDetectorImpl final
{
public:
    NativeDarkModeChangeDetectorImpl()
    {
        if (! isUsingWaylandBackend())
            detector.emplace ([]
                              {
                                  if (auto* desktop = Desktop::getInstanceWithoutCreating())
                                      desktop->darkModeChanged();
                              });
    }

    bool isDarkModeEnabled() const noexcept
    {
        return detector.has_value() && detector->isDarkModeEnabled();
    }

private:
    std::optional<X11DarkModeChangeDetector> detector;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NativeDarkModeChangeDetectorImpl)
};

std::unique_ptr<Desktop::NativeDarkModeChangeDetectorImpl> Desktop::createNativeDarkModeChangeDetectorImpl()
{
    return std::make_unique<NativeDarkModeChangeDetectorImpl>();
}

bool Desktop::isDarkModeActive() const
{
    return nativeDarkModeChangeDetectorImpl->isDarkModeEnabled();
}

static bool screenSaverAllowed = true;

void Desktop::setScreenSaverEnabled (bool isEnabled)
{
    if (screenSaverAllowed != isEnabled)
    {
        screenSaverAllowed = isEnabled;
        XWindowSystem::getInstance()->setScreenSaverEnabled (screenSaverAllowed);
    }
}

bool Desktop::isScreenSaverEnabled()
{
    return screenSaverAllowed;
}

double Desktop::getDefaultMasterScale()                             { return 1.0; }

Desktop::DisplayOrientation Desktop::getCurrentOrientation() const  { return upright; }
void Desktop::allowedOrientationsChanged()                          {}

//==============================================================================
bool detail::MouseInputSourceList::addSource()
{
    auto numSources = sources.size();

    if (numSources == 0 || canUseTouch())
    {
        addSource (numSources, numSources == 0 ? MouseInputSource::InputSourceType::mouse
                                               : MouseInputSource::InputSourceType::touch);
        return true;
    }

    return false;
}

bool detail::MouseInputSourceList::canUseTouch() const
{
    if (isUsingWaylandBackend())
        return WaylandWindowSystem::getInstance()->isTouchBound();

    return XWindowSystem::getInstance()->canUseMultiTouch();
}

Point<float> MouseInputSource::getCurrentRawMousePosition()
{
    if (getPointerBackend() == LinuxInputBackend::wayland)
        return WaylandWindowSystem::getInstance()->getCurrentMousePosition();

    auto* windowSystem = XWindowSystem::getInstance();
    return detail::ScalingHelpers::scaledScreenPosToUnscaled (windowSystem->physicalToLogical (windowSystem->getCurrentMousePosition()));
}

void MouseInputSource::setRawMousePosition (Point<float> newPosition)
{
    if (getPointerBackend() == LinuxInputBackend::wayland)
    {
        auto* waylandWindowSystem = WaylandWindowSystem::getInstance();

        // Only a locked pointer can be moved, and unbounded mouse movement may move the pointer
        // before it hides the cursor.
        if (Desktop::getInstance().getMainMouseSource().isUnboundedMouseMovementEnabled())
            waylandWindowSystem->setPointerLocked (true);

        waylandWindowSystem->setMousePosition (newPosition);
        return;
    }

    auto* windowSystem = XWindowSystem::getInstance();
    windowSystem->setMousePosition (windowSystem->logicalToPhysical (detail::ScalingHelpers::unscaledScreenPosToScaled (newPosition)));
}

//==============================================================================
class MouseCursor::PlatformSpecificHandle
{
public:
    explicit PlatformSpecificHandle (MouseCursor::StandardCursorType type)
        : cursorInfo (type) {}

    explicit PlatformSpecificHandle (const detail::CustomMouseCursorInfo& info)
        : cursorInfo (info) {}

    static void showInWindow (PlatformSpecificHandle* handle, ComponentPeer* peer)
    {
        if (peer == nullptr)
            return;

        if (isWaylandComponentPeer (peer))
        {
            WaylandMouseCursor::showInWindow (handle != nullptr ? &handle->getCursor (handle->waylandCursor) : nullptr, *peer);

            // Unbounded mouse movement hides the cursor for as long as the pointer may go beyond
            // the screen, which a Wayland pointer can only do while it is locked.
            WaylandWindowSystem::getInstance()->setPointerLocked (handle != nullptr && handle->hidesCursor()
                                                                   && Desktop::getInstance().getMainMouseSource().isUnboundedMouseMovementEnabled());
        }
        else
        {
            X11MouseCursor::showInWindow (handle != nullptr ? &handle->getCursor (handle->x11Cursor) : nullptr, *peer);
        }
    }

private:
    bool hidesCursor() const
    {
        const auto* type = std::get_if<MouseCursor::StandardCursorType> (&cursorInfo);
        return type != nullptr && *type == MouseCursor::NoCursor;
    }

    template <typename CursorType>
    CursorType& getCursor (std::optional<CursorType>& cursor)
    {
        if (! cursor.has_value())
        {
            if (const auto* type = std::get_if<MouseCursor::StandardCursorType> (&cursorInfo))
                cursor.emplace (*type);
            else if (const auto* info = std::get_if<detail::CustomMouseCursorInfo> (&cursorInfo))
                cursor.emplace (*info);
        }

        return *cursor;
    }

    std::variant<MouseCursor::StandardCursorType, detail::CustomMouseCursorInfo> cursorInfo;
    std::optional<X11MouseCursor> x11Cursor;
    std::optional<WaylandMouseCursor> waylandCursor;

    JUCE_DECLARE_NON_COPYABLE (PlatformSpecificHandle)
    JUCE_DECLARE_NON_MOVEABLE (PlatformSpecificHandle)
};

//==============================================================================
static ComponentPeer* getPeerForDragEvent (Component* sourceComp)
{
    if (sourceComp == nullptr)
        if (auto* draggingSource = Desktop::getInstance().getDraggingMouseSource (0))
            sourceComp = draggingSource->getComponentUnderMouse();

    if (sourceComp != nullptr)
        return sourceComp->getPeer();

    return nullptr;
}

bool DragAndDropContainer::performExternalDragDropOfFiles (const StringArray& files, bool canMoveFiles,
                                                           Component* sourceComp, std::function<void()> callback)
{
    if (files.isEmpty())
        return false;

    if (auto* peer = getPeerForDragEvent (sourceComp))
    {
        if (isWaylandComponentPeer (peer))
            return performWaylandExternalDragDropOfFiles (*peer, files, canMoveFiles, std::move (callback));

        return XWindowSystem::getInstance()->externalDragFileInit (peer, files, canMoveFiles, std::move (callback));
    }

    // This method must be called in response to a component's mouseDown or mouseDrag event!
    jassertfalse;
    return false;
}

bool DragAndDropContainer::performExternalDragDropOfText (const String& text, Component* sourceComp,
                                                          std::function<void()> callback)
{
    if (text.isEmpty())
        return false;

    if (auto* peer = getPeerForDragEvent (sourceComp))
    {
        if (isWaylandComponentPeer (peer))
            return performWaylandExternalDragDropOfText (*peer, text, std::move (callback));

        return XWindowSystem::getInstance()->externalDragTextInit (peer, text, std::move (callback));
    }

    // This method must be called in response to a component's mouseDown or mouseDrag event!
    jassertfalse;
    return false;
}

//==============================================================================
// The compositor mirrors the clipboard between its Wayland clients and Xwayland, but a Wayland
// client only receives selection offers while one of its surfaces holds the keyboard.
void SystemClipboard::copyTextToClipboard (const String& clipText)
{
    if (getKeyboardBackend() == LinuxInputBackend::wayland)
    {
        WaylandWindowSystem::getInstance()->copyTextToClipboard (clipText);
        return;
    }

    XWindowSystem::getInstance()->copyTextToClipboard (clipText);
}

String SystemClipboard::getTextFromClipboard()
{
    if (getKeyboardBackend() == LinuxInputBackend::wayland)
        return WaylandWindowSystem::getInstance()->getTextFromClipboard();

    return XWindowSystem::getInstance()->getTextFromClipboard();
}

//==============================================================================
bool KeyPress::isKeyCurrentlyDown (int keyCode)
{
    if (getKeyboardBackend() == LinuxInputBackend::wayland)
        return WaylandWindowSystem::getInstance()->isKeyCurrentlyDown (keyCode);

    return XWindowSystem::getInstance()->isKeyCurrentlyDown (keyCode);
}

void LookAndFeel::playAlertSound()
{
    std::cout << "\a" << std::flush;
}

//==============================================================================
Image detail::WindowingHelpers::createIconForFile (const File&)
{
    return {};
}

//==============================================================================
#if JUCE_UNIT_TESTS

class LinuxPeerBackendTests final : public UnitTest
{
public:
    LinuxPeerBackendTests()
        : UnitTest ("LinuxPeerBackend", UnitTestCategories::gui) {}

    void runTest() override
    {
        testCase ("Every window is an X11 window when Wayland can't be used", [&]
        {
            for (const auto hasWaylandParent : { false, true })
                for (const auto hasX11ParentOrOwner : { false, true })
                    expect (needsX11Peer (false, hasWaylandParent, hasX11ParentOrOwner));
        });

        testCase ("A window with a Wayland parent is a Wayland window, even when its owner is an X11 window", [&]
        {
            expect (! needsX11Peer (true, true, false));
            expect (! needsX11Peer (true, true, true));
        });

        testCase ("A window without a Wayland parent follows its X11 parent or owner", [&]
        {
            expect (needsX11Peer (true, false, true));
            expect (! needsX11Peer (true, false, false));
        });
    }
};

static LinuxPeerBackendTests linuxPeerBackendTests;

#endif

} // namespace juce
