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
namespace XWindowSystemUtilities
{
    //==============================================================================
    /** A handy struct that uses XLockDisplay and XUnlockDisplay to lock the X server
        using RAII.

        @tags{GUI}
    */
    struct ScopedXLock
    {
        ScopedXLock();
        ~ScopedXLock();
    };

    //==============================================================================
    /** Gets a specified window property and stores its associated data, freeing it
        on deletion.

        @tags{GUI}
    */
    struct GetXProperty
    {
        GetXProperty (::Display* display, ::Window windowH, Atom property,
                      long offset, long length, bool shouldDelete, Atom requestedType);
        ~GetXProperty();

        bool success = false;
        unsigned char* data = nullptr;
        unsigned long numItems = 0, bytesLeft = 0;
        Atom actualType;
        int actualFormat = -1;
    };

    //==============================================================================
    /** Initialises and stores some atoms for the display.

        @tags{GUI}
    */
    struct Atoms
    {
        enum ProtocolItems
        {
            TAKE_FOCUS = 0,
            DELETE_WINDOW = 1,
            PING = 2
        };

        Atoms() = default;
        explicit Atoms (::Display*);

        static Atom getIfExists (::Display*, const char* name);
        static Atom getCreating (::Display*, const char* name);

        static String getName (::Display*, Atom);
        static bool isMimeTypeFile (::Display*, Atom);

        static constexpr unsigned long DndVersion = 3;

        Atom protocols, protocolList[3], changeState, state, userTime, activeWin, pid, windowType, windowState,
             windowStateHidden, windowStateMaximisedHorz, windowStateMaximisedVert, workArea, currentDesktop,
             XdndAware, XdndEnter, XdndLeave, XdndPosition, XdndStatus, XdndDrop, XdndFinished, XdndSelection,
             XdndTypeList, XdndActionList, XdndActionDescription, XdndActionCopy, XdndActionPrivate,
             XembedMsgType, XembedInfo, allowedActions[5], allowedMimeTypes[4], utf8String, clipboard, targets;
    };

    //==============================================================================
    /** Represents a setting according to the XSETTINGS specification.

        @tags{GUI}
    */
    struct XSetting
    {
        enum class Type
        {
            integer,
            string,
            colour,
            invalid
        };

        XSetting() = default;

        XSetting (const String& n, int v)            : name (n), type (Type::integer), integerValue (v)  {}
        XSetting (const String& n, const String& v)  : name (n), type (Type::string),  stringValue (v)   {}
        XSetting (const String& n, const Colour& v)  : name (n), type (Type::colour),  colourValue (v)   {}

        bool isValid() const noexcept  { return type != Type::invalid; }

        String name;
        Type type = Type::invalid;

        int integerValue = -1;
        String stringValue;
        Colour colourValue;
    };

    /** Parses and stores the X11 settings for a display according to the XSETTINGS
        specification.

        @tags{GUI}
    */
    class XSettings
    {
    public:
        static std::unique_ptr<XSettings> createXSettings (::Display*);

        //==============================================================================
        void update();
        ::Window getSettingsWindow() const noexcept  { return settingsWindow; }

        XSetting getSetting (const String& settingName) const;

        //==============================================================================
        struct Listener
        {
            virtual ~Listener() = default;
            virtual void settingChanged (const XSetting& settingThatHasChanged) = 0;
        };

        void addListener (Listener* listenerToAdd)        { listeners.add (listenerToAdd); }
        void removeListener (Listener* listenerToRemove)  { listeners.remove (listenerToRemove); }

    private:
        ::Display* display = nullptr;
        ::Window settingsWindow = None;
        Atom settingsAtom;

        int lastUpdateSerial = -1;

        std::unordered_map<String, XSetting> settings;
        ListenerList<Listener> listeners;

        XSettings (::Display*, Atom, ::Window);

        //==============================================================================
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XSettings)
    };
}

//==============================================================================
class X11ComponentPeer;

class XWindowSystem  : public DeletedAtShutdown
{
public:
    //==============================================================================
    ::Window createWindow (::Window parentWindow, X11ComponentPeer*);
    void destroyWindow    (::Window);

    void setTitle (::Window, const String&) const;
    void setTransientFor (::Window, ::Window parentWindow) const;
    ::Window getTransientFor (::Window) const;
    ::Window findTopLevelClientWindowOf (::Window) const;
    void setIcon (::Window , const Image&) const;
    void setVisible (::Window, bool shouldBeVisible) const;
    [[nodiscard]] std::optional<unsigned long> setBounds (::Window, Rectangle<int>, bool fullScreen) const;
    void updateSizeHints (::Window, ComponentPeer&, Rectangle<int> physicalBounds) const;

    ComponentPeer::OptionalBorderSize getBorderSize (::Window) const;
    Rectangle<int> getWindowBounds (::Window, ::Window parentWindow);
    Point<int> getPhysicalParentScreenPosition() const;
    Point<int> getScreenPosition (::Window) const;

    bool contains (::Window, Point<int> localPos) const;

    void setMinimised (::Window, bool shouldBeMinimised) const;
    bool isMinimised  (::Window) const;
    void setMinimiseAllowed (::Window, int styleFlags, bool allowed) const;
    bool isFullScreen (::Window) const;
    bool hasFullScreenState (::Window) const;

    void setMaximised (::Window, bool shouldBeMinimised) const;
    void setFullScreenState (ComponentPeer&, bool shouldBeFullScreen) const;

    void toFront  (::Window, bool makeActive) const;
    void toBehind (::Window, ::Window otherWindow) const;

    bool isFocused (::Window) const;
    bool isWindowOfFocusedClient (::Window) const;
    bool grabFocus (::Window) const;

    bool canUseSemiTransparentWindows() const;
    bool canUseARGBImages() const;
    bool canUseMultiTouch() const;
    bool isDarkModeActive() const;

    int getNumPaintsPendingForWindow (::Window);
    void processPendingPaintsForWindow (::Window);
    void addPendingPaintForWindow (::Window);
    void removePendingPaintForWindow (::Window);

    Image createImage (bool isSemiTransparentWindow, int width, int height, bool argb) const;
    void blitToWindow (::Window, Image, Rectangle<int> destinationRect, Rectangle<int> totalRect) const;

    void setScreenSaverEnabled (bool enabled) const;

    Point<float> getCurrentMousePosition() const;
    void setMousePosition (Point<float> pos) const;

    Cursor createCustomMouseCursorInfo (const Image&, Point<int> hotspot) const;
    void deleteMouseCursor (Cursor cursorHandle) const;
    Cursor createStandardMouseCursor (MouseCursor::StandardCursorType) const;
    void showCursor (::Window, Cursor cursorHandle) const;

    bool isKeyCurrentlyDown (int keyCode) const;
    ModifierKeys getNativeRealtimeModifiers() const;

    Array<Displays::Display> findDisplays (float masterScale) const;
    void setDisplaysChangedCallback (std::function<void()> callback)  { displaysChangedCallback = std::move (callback); }
    bool hasDisplaysChangedCallback() const noexcept                  { return displaysChangedCallback != nullptr; }

    /*  An X server that is used while the desktop's displays describe Wayland outputs is taken to
        be Xwayland, which has a scale of its own: the number of its pixels to one of the
        compositor's logical pixels. Returns nullopt when the desktop's displays are the X
        server's, or when the scale can't be found.
    */
    std::optional<double> getXwaylandScale() const;

    // The scale that a display of the desktop would have for Xwayland's screen, which includes the
    // desktop's global scale
    std::optional<double> getXwaylandDisplayScale() const;

    // The logical coordinates are those of the desktop's displays, as they are for Displays
    Point<float> logicalToPhysical (Point<float> logical) const;
    Point<float> physicalToLogical (Point<float> physical) const;
    const Displays::Display* getDisplayForPhysicalBounds (Rectangle<int> physicalBounds) const;

    ::Window createKeyProxy (::Window);
    void deleteKeyProxy (::Window) const;

    bool externalDragFileInit (ComponentPeer*, const StringArray& files, bool canMove, std::function<void()>&& callback) const;
    bool externalDragTextInit (ComponentPeer*, const String& text, std::function<void()>&& callback) const;

    void copyTextToClipboard (const String&);
    String getTextFromClipboard() const;
    String getLocalClipboardContent() const noexcept  { return localClipboardContent; }

    ::Display* getDisplay() const noexcept                            { return display; }
    const XWindowSystemUtilities::Atoms& getAtoms() const noexcept    { return atoms; }
    XWindowSystemUtilities::XSettings* getXSettings() const noexcept  { return xSettings.get(); }

    bool isX11Available() const noexcept  { return xIsAvailable; }

    void startHostManagedResize (::Window window,
                                 ResizableBorderComponent::Zone zone);

    bool grabPointerForExternalDrag (::Window, Cursor) const;
    void ungrabPointer() const;

    static String getWindowScalingFactorSettingName()  { return "Gdk/WindowScalingFactor"; }
    static String getThemeNameSettingName()            { return "Net/ThemeName"; }

    //==============================================================================
    void handleWindowMessage (X11ComponentPeer*, XEvent&) const;
    bool isParentWindowOf (::Window, ::Window possibleChild) const;

    //==============================================================================
    JUCE_DECLARE_SINGLETON_INLINE (XWindowSystem, false)

private:
    XWindowSystem();
    ~XWindowSystem();

    //==============================================================================
    struct VisualAndDepth
    {
        Visual* visual;
        int depth;
    };

    struct DisplayVisuals
    {
        explicit DisplayVisuals (::Display*);

        VisualAndDepth getBestVisualForWindow (bool) const;
        bool isValid() const noexcept;

        Visual* visual16Bit = nullptr;
        Visual* visual24Bit = nullptr;
        Visual* visual32Bit = nullptr;
    };

    bool initialiseXDisplay();
    void destroyXDisplay();
    void dispatchPendingEvents();
    static int afterXRequest (::Display*);

    //==============================================================================
    ::Window getFocusWindow (::Window) const;

    bool isFrontWindow (::Window) const;

    //==============================================================================
    void xchangeProperty (::Window, Atom, Atom, int, const void*, int) const;

    void removeWindowDecorations (::Window) const;
    void addWindowButtons        (::Window, int) const;
    void setWindowType           (::Window, int) const;

    void initialisePointerMap();
    void deleteIconPixmaps (::Window) const;
    void updateModifierMappings() const;

    long getUserTime (::Window) const;
    void activateWindow (::Window, ::Time) const;
    bool isHidden (Window) const;
    bool isIconic (Window) const;

    void initialiseXSettings();

    //==============================================================================
    void handleKeyPressEvent        (X11ComponentPeer*, XKeyEvent&) const;
    void handleKeyReleaseEvent      (X11ComponentPeer*, const XKeyEvent&) const;
    void handleWheelEvent           (X11ComponentPeer*, int64, Point<float>, float stepsX, float stepsY, bool isSmooth) const;
    void handleButtonPressEvent     (X11ComponentPeer*, int64, Point<float>, int) const;
    void handleButtonPressEvent     (X11ComponentPeer*, int, int, ::Time, Point<double>) const;
    void handleButtonPressEvent     (X11ComponentPeer*, const XButtonPressedEvent&) const;
    void handleButtonReleaseEvent   (X11ComponentPeer*, int, int, ::Time, Point<double>) const;
    void handleButtonReleaseEvent   (X11ComponentPeer*, const XButtonReleasedEvent&) const;
    void handleMotionNotifyEvent    (X11ComponentPeer*, int, ::Time, Point<double>) const;
    void handleMotionNotifyEvent    (X11ComponentPeer*, const XPointerMovedEvent&) const;
    void handleEnterNotifyEvent     (X11ComponentPeer*, const XEnterWindowEvent&) const;
    void handleLeaveNotifyEvent     (X11ComponentPeer*, const XLeaveWindowEvent&) const;
    void handleFocusInEvent         (X11ComponentPeer*) const;
    void handleFocusOutEvent        (X11ComponentPeer*) const;
    void handleExposeEvent          (X11ComponentPeer*, XExposeEvent&) const;
    void handleConfigureNotifyEvent (X11ComponentPeer*, XConfigureEvent&) const;
    void handleGravityNotify        (X11ComponentPeer*) const;
    void handleReparentNotify       (X11ComponentPeer*, const XReparentEvent&) const;
    void handleHostWindowMoved      (X11ComponentPeer*) const;
    void propertyNotifyEvent        (X11ComponentPeer*, const XPropertyEvent&) const;
    void handleMappingNotify        (XMappingEvent&) const;
    void handleClientMessageEvent   (X11ComponentPeer*, XClientMessageEvent&, XEvent&) const;
    void handleXEmbedMessage        (X11ComponentPeer*, XClientMessageEvent&) const;

   #if JUCE_USE_XINPUT
    void handleXIDeviceEvent        (X11ComponentPeer*, int, XIDeviceEvent&) const;
   #endif

    void dismissBlockingModals      (X11ComponentPeer*) const;
    void dismissBlockingModals      (X11ComponentPeer*, const XConfigureEvent&) const;

    ::Window findTopLevelWindowOf (::Window) const;
    Point<int> queryPointerPosition() const;
    void clickForwarded (const XButtonEvent&);
    void pointerSeenByServer();

    static void windowMessageReceive (XEvent&);

    //==============================================================================
    bool xIsAvailable = false;

    XWindowSystemUtilities::Atoms atoms;
    ::Display* display = nullptr;
    int (*previousAfterFunction) (::Display*) = nullptr;
    std::atomic<bool> dispatchPosted { false };
    std::unique_ptr<DisplayVisuals> displayVisuals;
    std::unique_ptr<XWindowSystemUtilities::XSettings> xSettings;

   #if JUCE_USE_XSHM
    std::map<::Window, int> shmPaintsPendingMap;
   #endif

    // Returns true if the displays need to be found again
    bool updateWorkAreas (Atom changedProperty);

    std::function<void()> displaysChangedCallback;
    std::vector<Rectangle<int>> currentWorkAreas;
    int screenWidth = 0;

    int shmCompletionEvent = 0;
    unsigned char pointerMap[9]{};
    String localClipboardContent;

    Point<int> parentScreenPosition;

    // A click that another client forwards to one of our windows carries its position on the
    // screen, but the X server hasn't seen the pointer there. Under Xwayland the server only
    // sees the pointer while it is over an X window, and reports the position where it last saw
    // it until then. That report is the only sign of the pointer moving over another client's
    // window, so the click is kept until the report changes, not only until the next pointer
    // event.
    struct ForwardedClick
    {
        Point<int> screenPosition;
        Point<int> positionReportedByServer;

        bool isCurrent (Point<int> currentReportedPosition) const
        {
            return currentReportedPosition == positionReportedByServer;
        }
    };

    std::optional<ForwardedClick> lastForwardedClick;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XWindowSystem)
};

} // namespace juce
