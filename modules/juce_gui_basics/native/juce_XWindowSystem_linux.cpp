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

#if JUCE_DEBUG && ! defined (JUCE_DEBUG_XERRORS)
 #define JUCE_DEBUG_XERRORS 1

 #if ! defined (JUCE_DEBUG_XERRORS_SYNCHRONOUSLY)
  #define JUCE_DEBUG_XERRORS_SYNCHRONOUSLY 0
 #endif
#endif

#if JUCE_MODULE_AVAILABLE_juce_gui_extra
 #define JUCE_X11_SUPPORTS_XEMBED 1
#else
 #define JUCE_X11_SUPPORTS_XEMBED 0
#endif

namespace
{
    struct XFreeDeleter
    {
        void operator() (void* ptr) const
        {
            if (ptr != nullptr)
                X11Symbols::getInstance()->xFree (ptr);
        }
    };

    template <typename Data>
    std::unique_ptr<Data, XFreeDeleter> makeXFreePtr (Data* raw) { return std::unique_ptr<Data, XFreeDeleter> (raw); }

    template <typename Data, typename Deleter>
    std::unique_ptr<Data, Deleter> makeDeletedPtr (Data* raw, const Deleter& d) { return std::unique_ptr<Data, Deleter> (raw, d); }

    template <typename XValueType>
    struct XValueHolder
    {
        XValueHolder (XValueType&& xv, const std::function<void(XValueType&)>& cleanup)
            : value (std::move (xv)), cleanupFunc (cleanup)
        {}

        ~XValueHolder()
        {
            cleanupFunc (value);
        }

        XValueType value;
        std::function<void(XValueType&)> cleanupFunc;
    };
}

//==============================================================================
XWindowSystemUtilities::ScopedXLock::ScopedXLock()
{
    if (auto* xWindow = XWindowSystem::getInstanceWithoutCreating())
        if (auto* d = xWindow->getDisplay())
            X11Symbols::getInstance()->xLockDisplay (d);
}

XWindowSystemUtilities::ScopedXLock::~ScopedXLock()
{
    if (auto* xWindow = XWindowSystem::getInstanceWithoutCreating())
        if (auto* d = xWindow->getDisplay())
            X11Symbols::getInstance()->xUnlockDisplay (d);
}

//==============================================================================
XWindowSystemUtilities::Atoms::Atoms (::Display* display)
{
    protocols                    = getCreating (display, "WM_PROTOCOLS");
    protocolList [TAKE_FOCUS]    = getCreating (display, "WM_TAKE_FOCUS");
    protocolList [DELETE_WINDOW] = getCreating (display, "WM_DELETE_WINDOW");
    protocolList [PING]          = getCreating (display, "_NET_WM_PING");
    changeState                  = getCreating (display, "WM_CHANGE_STATE");
    state                        = getIfExists (display, "WM_STATE");
    userTime                     = getCreating (display, "_NET_WM_USER_TIME");
    activeWin                    = getCreating (display, "_NET_ACTIVE_WINDOW");
    pid                          = getCreating (display, "_NET_WM_PID");
    windowType                   = getIfExists (display, "_NET_WM_WINDOW_TYPE");
    windowState                  = getIfExists (display, "_NET_WM_STATE");
    windowStateHidden            = getIfExists (display, "_NET_WM_STATE_HIDDEN");
    windowStateMaximisedHorz     = getIfExists (display, "_NET_WM_STATE_MAXIMIZED_HORZ");
    windowStateMaximisedVert     = getIfExists (display, "_NET_WM_STATE_MAXIMIZED_VERT");
    workArea                     = getIfExists (display, "_NET_WORKAREA");
    currentDesktop               = getIfExists (display, "_NET_CURRENT_DESKTOP");

    XdndAware                    = getCreating (display, "XdndAware");
    XdndEnter                    = getCreating (display, "XdndEnter");
    XdndLeave                    = getCreating (display, "XdndLeave");
    XdndPosition                 = getCreating (display, "XdndPosition");
    XdndStatus                   = getCreating (display, "XdndStatus");
    XdndDrop                     = getCreating (display, "XdndDrop");
    XdndFinished                 = getCreating (display, "XdndFinished");
    XdndSelection                = getCreating (display, "XdndSelection");

    XdndTypeList                 = getCreating (display, "XdndTypeList");
    XdndActionList               = getCreating (display, "XdndActionList");
    XdndActionCopy               = getCreating (display, "XdndActionCopy");
    XdndActionPrivate            = getCreating (display, "XdndActionPrivate");
    XdndActionDescription        = getCreating (display, "XdndActionDescription");

    XembedMsgType                = getCreating (display, "_XEMBED");
    XembedInfo                   = getCreating (display, "_XEMBED_INFO");

    allowedMimeTypes[0]          = getCreating (display, "UTF8_STRING");
    allowedMimeTypes[1]          = getCreating (display, "text/plain;charset=utf-8");
    allowedMimeTypes[2]          = getCreating (display, "text/plain");
    allowedMimeTypes[3]          = getCreating (display, "text/uri-list");

    allowedActions[0]            = getCreating (display, "XdndActionMove");
    allowedActions[1]            = XdndActionCopy;
    allowedActions[2]            = getCreating (display, "XdndActionLink");
    allowedActions[3]            = getCreating (display, "XdndActionAsk");
    allowedActions[4]            = XdndActionPrivate;

    utf8String                   = getCreating (display, "UTF8_STRING");
    clipboard                    = getCreating (display, "CLIPBOARD");
    targets                      = getCreating (display, "TARGETS");
}

Atom XWindowSystemUtilities::Atoms::getIfExists (::Display* display, const char* name)
{
    return X11Symbols::getInstance()->xInternAtom (display, name, True);
}

Atom XWindowSystemUtilities::Atoms::getCreating (::Display* display, const char* name)
{
    return X11Symbols::getInstance()->xInternAtom (display, name, False);
}

String XWindowSystemUtilities::Atoms::getName (::Display* display, Atom atom)
{
    if (atom == None)
        return "None";

    return makeXFreePtr (X11Symbols::getInstance()->xGetAtomName (display, atom)).get();
}

bool XWindowSystemUtilities::Atoms::isMimeTypeFile (::Display* display, Atom atom)
{
    return getName (display, atom).equalsIgnoreCase ("text/uri-list");
}

//==============================================================================
XWindowSystemUtilities::GetXProperty::GetXProperty (::Display* display, Window window, Atom atom,
                                                    long offset, long length, bool shouldDelete, Atom requestedType)
{
    jassert (window != None);

    if (window == None || atom == None)
        return;

    success = (X11Symbols::getInstance()->xGetWindowProperty (display, window, atom, offset, length,
                                                              (Bool) shouldDelete, requestedType, &actualType,
                                                              &actualFormat, &numItems, &bytesLeft, &data) == Success)
                && data != nullptr;
}

XWindowSystemUtilities::GetXProperty::~GetXProperty()
{
    if (data != nullptr)
        X11Symbols::getInstance()->xFree (data);
}

//==============================================================================
std::unique_ptr<XWindowSystemUtilities::XSettings> XWindowSystemUtilities::XSettings::createXSettings (::Display* d)
{
    const auto settingsAtom = Atoms::getCreating (d, "_XSETTINGS_SETTINGS");
    const auto settingsWindow = X11Symbols::getInstance()->xGetSelectionOwner (d,
                                                                               Atoms::getCreating (d, "_XSETTINGS_S0"));

    if (settingsWindow == None)
        return {};

    return rawToUniquePtr (new XWindowSystemUtilities::XSettings (d, settingsWindow, settingsAtom));
}

XWindowSystemUtilities::XSettings::XSettings (::Display* d, ::Window settingsWindowIn, Atom settingsAtomIn)
    : display (d), settingsWindow (settingsWindowIn), settingsAtom (settingsAtomIn)
{
    update();
}

XWindowSystemUtilities::XSetting XWindowSystemUtilities::XSettings::getSetting (const String& name) const
{
    const auto iter = settings.find (name);

    if (iter != settings.end())
        return iter->second;

    return {};
}

void XWindowSystemUtilities::XSettings::update()
{
    const GetXProperty prop { display,
                              settingsWindow,
                              settingsAtom,
                              0L,
                              std::numeric_limits<long>::max(),
                              false,
                              settingsAtom };

    if (prop.success
        && prop.actualType == settingsAtom
        && prop.actualFormat == 8
        && prop.numItems > 0)
    {
        const auto bytes = (size_t) prop.numItems;
        auto* data = prop.data;
        size_t byteNum = 0;

        const auto increment = [&] (size_t amount)
        {
            data    += amount;
            byteNum += amount;
        };

        struct Header
        {
            CARD8 byteOrder;
            CARD8 padding[3];
            CARD32 serial;
            CARD32 nSettings;
        };

        const auto* header = unalignedPointerCast<const Header*> (data);
        const auto headerSerial = (int) header->serial;
        increment (sizeof (Header));

        const auto readCARD16 = [&]() -> CARD16
        {
            if (byteNum + sizeof (CARD16) > bytes)
                return {};

            const auto value = header->byteOrder == MSBFirst ? ByteOrder::bigEndianShort (data)
                                                             : ByteOrder::littleEndianShort (data);
            increment (sizeof (CARD16));
            return value;
        };

        const auto readCARD32 = [&]() -> CARD32
        {
            if (byteNum + sizeof (CARD32) > bytes)
                return {};

            const auto value = header->byteOrder == MSBFirst ? ByteOrder::bigEndianInt (data)
                                                             : ByteOrder::littleEndianInt (data);
            increment (sizeof (CARD32));
            return value;
        };

        const auto readString = [&] (size_t nameLen) -> String
        {
            const auto padded = (nameLen + 3) & (~(size_t) 3);

            if (byteNum + padded > bytes)
                return {};

            auto* ptr = reinterpret_cast<const char*> (data);
            const String result (ptr, nameLen);
            increment (padded);
            return result;
        };

        CARD16 setting = 0;

        while (byteNum < bytes && setting < header->nSettings)
        {
            const auto type = *reinterpret_cast<const char*> (data);
            increment (2);

            const auto name   = readString (readCARD16());
            const auto serial = (int) readCARD32();

            enum { XSettingsTypeInteger, XSettingsTypeString, XSettingsTypeColor };

            const auto parsedSetting = [&]() -> XSetting
            {
                switch (type)
                {
                    case XSettingsTypeInteger:
                        return { name, (int) readCARD32() };

                    case XSettingsTypeString:
                        return { name, readString (readCARD32()) };

                    case XSettingsTypeColor:
                        // Order is important, these should be kept as separate statements!
                        const auto r = (uint8) readCARD16();
                        const auto g = (uint8) readCARD16();
                        const auto b = (uint8) readCARD16();
                        const auto a = (uint8) readCARD16();
                        return { name, Colour { r, g, b, a } };
                }

                return {};
            }();

            if (serial > lastUpdateSerial)
            {
                settings[parsedSetting.name] = parsedSetting;
                listeners.call ([&parsedSetting] (Listener& l) { l.settingChanged (parsedSetting); });
            }

            setting += 1;
        }

        lastUpdateSerial = headerSerial;
    }
}

//==============================================================================
::Window juce_messageWindowHandle;
XContext windowHandleXContext;

#if JUCE_X11_SUPPORTS_XEMBED
 bool juce_handleXEmbedEvent (ComponentPeer*, void*);
 unsigned long juce_getCurrentFocusWindow (ComponentPeer*);
#endif

struct MotifWmHints
{
    // Mirrors the MWM_HINTS constants in Motif's MwmUtil.h
    enum Flags : unsigned long
    {
        flagFunctions   = 1 << 0,
        flagDecorations = 1 << 1
    };

    // Mirrors the MWM_FUNC constants in Motif's MwmUtil.h
    enum Functions : unsigned long
    {
        functionResize   = 1 << 1,
        functionMove     = 1 << 2,
        functionMinimise = 1 << 3,
        functionMaximise = 1 << 4,
        functionClose    = 1 << 5
    };

    // Mirrors the MWM_DECOR constants in Motif's MwmUtil.h
    enum Decorations : unsigned long
    {
        decorationBorder       = 1 << 1,
        decorationResizeHandle = 1 << 2,
        decorationTitle        = 1 << 3,
        decorationMenu         = 1 << 4,
        decorationMinimise     = 1 << 5,
        decorationMaximise     = 1 << 6
    };

    unsigned long flags       = 0;
    unsigned long functions   = 0;
    unsigned long decorations = 0;
    long          input_mode  = 0;
    unsigned long status      = 0;
};

//=============================== X11 - Error Handling =========================
namespace X11ErrorHandling
{
    static XErrorHandler   oldErrorHandler   = {};
    static XIOErrorHandler oldIOErrorHandler = {};

    // Usually happens when client-server connection is broken
    static int ioErrorHandler (::Display*)
    {
        DBG ("ERROR: connection to X server broken, terminating.");

        if (JUCEApplicationBase::isStandaloneApp())
            MessageManager::getInstance()->stopDispatchLoop();

        return 0;
    }

    static int errorHandler ([[maybe_unused]] ::Display* display, [[maybe_unused]] XErrorEvent* event)
    {
       #if JUCE_DEBUG_XERRORS
        char errorStr[64]   = { 0 };
        char requestStr[64] = { 0 };

        X11Symbols::getInstance()->xGetErrorText (display, event->error_code, errorStr, 64);
        X11Symbols::getInstance()->xGetErrorDatabaseText (display, "XRequest", String (event->request_code).toUTF8(), "Unknown", requestStr, 64);

        DBG ("ERROR: X returned " << errorStr << " for operation " << requestStr);
       #endif

        return 0;
    }

    static void installXErrorHandlers()
    {
        oldIOErrorHandler = X11Symbols::getInstance()->xSetIOErrorHandler (ioErrorHandler);
        oldErrorHandler   = X11Symbols::getInstance()->xSetErrorHandler   (errorHandler);
    }

    static void removeXErrorHandlers()
    {
        X11Symbols::getInstance()->xSetIOErrorHandler (oldIOErrorHandler);
        oldIOErrorHandler = {};

        X11Symbols::getInstance()->xSetErrorHandler (oldErrorHandler);
        oldErrorHandler = {};
    }
}

//=============================== X11 - Keys ===================================
namespace Keys
{
    enum MouseButtons
    {
        NoButton = 0,
        LeftButton = 1,
        MiddleButton = 2,
        RightButton = 3,
        WheelUp = 4,
        WheelDown = 5,
        BackButton = 6,
        ForwardButton = 7,
        WheelLeft = 8,
        WheelRight = 9
    };

    static int AltMask = 0;
    static int NumLockMask = 0;
    static bool numLock = false;
    static bool capsLock = false;
    static char keyStates [32];
    static bool modifierKeysAreStale = false;

    static void refreshStaleModifierKeys()
    {
        if (modifierKeysAreStale)
        {
            XWindowSystem::getInstance()->getNativeRealtimeModifiers();
            modifierKeysAreStale = false;
        }
    }

    // Call this function when only the mouse keys need to be refreshed e.g. when the event
    // parameter already has information about the keys.
    static void refreshStaleMouseKeys()
    {
        if (modifierKeysAreStale)
        {
            const auto oldMods = ModifierKeys::getCurrentModifiers();
            XWindowSystem::getInstance()->getNativeRealtimeModifiers();
            ModifierKeys::currentModifiers = oldMods.withoutMouseButtons()
                                                    .withFlags (ModifierKeys::getCurrentModifiers().withOnlyMouseButtons()
                                                                                                   .getRawFlags());
            modifierKeysAreStale = false;
        }
    }
}

// The shared translation header writes its keysym values out by hand so it never needs the X11
// headers. This file has them, so check every value against the real X11 definition here.
static_assert (KeySymTranslation::keyAsterisk   == XK_asterisk);
static_assert (KeySymTranslation::keyPlus       == XK_plus);
static_assert (KeySymTranslation::keySlash      == XK_slash);
static_assert (KeySymTranslation::key0          == XK_0);
static_assert (KeySymTranslation::key1          == XK_1);
static_assert (KeySymTranslation::key2          == XK_2);
static_assert (KeySymTranslation::key3          == XK_3);
static_assert (KeySymTranslation::key4          == XK_4);
static_assert (KeySymTranslation::key5          == XK_5);
static_assert (KeySymTranslation::key6          == XK_6);
static_assert (KeySymTranslation::key7          == XK_7);
static_assert (KeySymTranslation::key8          == XK_8);
static_assert (KeySymTranslation::key9          == XK_9);
static_assert (KeySymTranslation::keyHyphen     == XK_hyphen);
static_assert (KeySymTranslation::keyISOLeftTab == XK_ISO_Left_Tab);
static_assert (KeySymTranslation::keyBackSpace  == XK_BackSpace);
static_assert (KeySymTranslation::keyTab        == XK_Tab);
static_assert (KeySymTranslation::keyReturn     == XK_Return);
static_assert (KeySymTranslation::keyScrollLock == XK_Scroll_Lock);
static_assert (KeySymTranslation::keyEscape     == XK_Escape);
static_assert (KeySymTranslation::keyHome       == XK_Home);
static_assert (KeySymTranslation::keyLeft       == XK_Left);
static_assert (KeySymTranslation::keyUp         == XK_Up);
static_assert (KeySymTranslation::keyRight      == XK_Right);
static_assert (KeySymTranslation::keyDown       == XK_Down);
static_assert (KeySymTranslation::keyPageUp     == XK_Page_Up);
static_assert (KeySymTranslation::keyPageDown   == XK_Page_Down);
static_assert (KeySymTranslation::keyEnd        == XK_End);
static_assert (KeySymTranslation::keyInsert     == XK_Insert);
static_assert (KeySymTranslation::keyNumLock    == XK_Num_Lock);
static_assert (KeySymTranslation::keyKPEnter    == XK_KP_Enter);
static_assert (KeySymTranslation::keyKPHome     == XK_KP_Home);
static_assert (KeySymTranslation::keyKPLeft     == XK_KP_Left);
static_assert (KeySymTranslation::keyKPUp       == XK_KP_Up);
static_assert (KeySymTranslation::keyKPRight    == XK_KP_Right);
static_assert (KeySymTranslation::keyKPDown     == XK_KP_Down);
static_assert (KeySymTranslation::keyKPPageUp   == XK_KP_Page_Up);
static_assert (KeySymTranslation::keyKPPageDown == XK_KP_Page_Down);
static_assert (KeySymTranslation::keyKPEnd      == XK_KP_End);
static_assert (KeySymTranslation::keyKPInsert   == XK_KP_Insert);
static_assert (KeySymTranslation::keyKPDelete   == XK_KP_Delete);
static_assert (KeySymTranslation::keyKPMultiply == XK_KP_Multiply);
static_assert (KeySymTranslation::keyKPAdd      == XK_KP_Add);
static_assert (KeySymTranslation::keyKPSubtract == XK_KP_Subtract);
static_assert (KeySymTranslation::keyKPDivide   == XK_KP_Divide);
static_assert (KeySymTranslation::keyKP0        == XK_KP_0);
static_assert (KeySymTranslation::keyKP1        == XK_KP_1);
static_assert (KeySymTranslation::keyKP2        == XK_KP_2);
static_assert (KeySymTranslation::keyKP3        == XK_KP_3);
static_assert (KeySymTranslation::keyKP4        == XK_KP_4);
static_assert (KeySymTranslation::keyKP5        == XK_KP_5);
static_assert (KeySymTranslation::keyKP6        == XK_KP_6);
static_assert (KeySymTranslation::keyKP7        == XK_KP_7);
static_assert (KeySymTranslation::keyKP8        == XK_KP_8);
static_assert (KeySymTranslation::keyKP9        == XK_KP_9);
static_assert (KeySymTranslation::keyF1         == XK_F1);
static_assert (KeySymTranslation::keyF35        == XK_F35);
static_assert (KeySymTranslation::keyShiftL     == XK_Shift_L);
static_assert (KeySymTranslation::keyShiftR     == XK_Shift_R);
static_assert (KeySymTranslation::keyControlL   == XK_Control_L);
static_assert (KeySymTranslation::keyControlR   == XK_Control_R);
static_assert (KeySymTranslation::keyCapsLock   == XK_Caps_Lock);
static_assert (KeySymTranslation::keyAltL       == XK_Alt_L);
static_assert (KeySymTranslation::keyAltR       == XK_Alt_R);
static_assert (KeySymTranslation::keyDelete     == XK_Delete);

const int KeyPress::spaceKey              = XK_space         & 0xff;
const int KeyPress::returnKey             = XK_Return        & 0xff;
const int KeyPress::escapeKey             = XK_Escape        & 0xff;
const int KeyPress::backspaceKey          = XK_BackSpace     & 0xff;
const int KeyPress::leftKey               = (XK_Left         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::rightKey              = (XK_Right        & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::upKey                 = (XK_Up           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::downKey               = (XK_Down         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::pageUpKey             = (XK_Page_Up      & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::pageDownKey           = (XK_Page_Down    & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::endKey                = (XK_End          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::homeKey               = (XK_Home         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::insertKey             = (XK_Insert       & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::deleteKey             = (XK_Delete       & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::tabKey                = XK_Tab           & 0xff;
const int KeyPress::F1Key                 = (XK_F1           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F2Key                 = (XK_F2           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F3Key                 = (XK_F3           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F4Key                 = (XK_F4           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F5Key                 = (XK_F5           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F6Key                 = (XK_F6           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F7Key                 = (XK_F7           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F8Key                 = (XK_F8           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F9Key                 = (XK_F9           & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F10Key                = (XK_F10          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F11Key                = (XK_F11          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F12Key                = (XK_F12          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F13Key                = (XK_F13          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F14Key                = (XK_F14          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F15Key                = (XK_F15          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F16Key                = (XK_F16          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F17Key                = (XK_F17          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F18Key                = (XK_F18          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F19Key                = (XK_F19          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F20Key                = (XK_F20          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F21Key                = (XK_F21          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F22Key                = (XK_F22          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F23Key                = (XK_F23          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F24Key                = (XK_F24          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F25Key                = (XK_F25          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F26Key                = (XK_F26          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F27Key                = (XK_F27          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F28Key                = (XK_F28          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F29Key                = (XK_F29          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F30Key                = (XK_F30          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F31Key                = (XK_F31          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F32Key                = (XK_F32          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F33Key                = (XK_F33          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F34Key                = (XK_F34          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::F35Key                = (XK_F35          & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad0            = (XK_KP_0         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad1            = (XK_KP_1         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad2            = (XK_KP_2         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad3            = (XK_KP_3         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad4            = (XK_KP_4         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad5            = (XK_KP_5         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad6            = (XK_KP_6         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad7            = (XK_KP_7         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad8            = (XK_KP_8         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPad9            = (XK_KP_9         & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadAdd          = (XK_KP_Add       & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadSubtract     = (XK_KP_Subtract  & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadMultiply     = (XK_KP_Multiply  & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadDivide       = (XK_KP_Divide    & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadSeparator    = (XK_KP_Separator & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadDecimalPoint = (XK_KP_Decimal   & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadEquals       = (XK_KP_Equal     & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::numberPadDelete       = (XK_KP_Delete    & 0xff) | KeySymTranslation::extendedKeyModifier;
const int KeyPress::playKey               = ((int) 0xffeeff00)       | KeySymTranslation::extendedKeyModifier;
const int KeyPress::stopKey               = ((int) 0xffeeff01)       | KeySymTranslation::extendedKeyModifier;
const int KeyPress::fastForwardKey        = ((int) 0xffeeff02)       | KeySymTranslation::extendedKeyModifier;
const int KeyPress::rewindKey             = ((int) 0xffeeff03)       | KeySymTranslation::extendedKeyModifier;

static void updateKeyStates (int keycode, bool press) noexcept
{
    auto keybyte = keycode >> 3;
    auto keybit = (1 << (keycode & 7));

    if (press)
        Keys::keyStates [keybyte] |= keybit;
    else
        Keys::keyStates [keybyte] &= ~keybit;
}

static void updateKeyModifiers (int status) noexcept
{
    Keys::numLock  = ((status & Keys::NumLockMask) != 0);
    Keys::capsLock = ((status & LockMask)          != 0);

    // A pointer event carries the X server's modifier state, which stops tracking the keys once a
    // Wayland window in this process holds the keyboard.
    if (! LinuxInputState::get().mayUpdateKeyboardState (LinuxInputBackend::x11))
        return;

    int keyMods = 0;

    if ((status & ShiftMask)     != 0) keyMods |= ModifierKeys::shiftModifier;
    if ((status & ControlMask)   != 0) keyMods |= ModifierKeys::ctrlModifier;
    if ((status & Keys::AltMask) != 0) keyMods |= ModifierKeys::altModifier;

    ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withOnlyMouseButtons().withFlags (keyMods);
}

static bool updateKeyModifiersFromSym (KeySym sym, bool press) noexcept
{
    int modifier = 0;
    bool isModifier = true;

    switch (sym)
    {
        case XK_Shift_L:
        case XK_Shift_R:   modifier = ModifierKeys::shiftModifier; break;

        case XK_Control_L:
        case XK_Control_R: modifier = ModifierKeys::ctrlModifier; break;

        case XK_Alt_L:
        case XK_Alt_R:     modifier = ModifierKeys::altModifier; break;

        case XK_Num_Lock:
            if (press)
                Keys::numLock = ! Keys::numLock;

            break;

        case XK_Caps_Lock:
            if (press)
                Keys::capsLock = ! Keys::capsLock;

            break;

        case XK_Scroll_Lock:
            break;

        default:
            isModifier = false;
            break;
    }

    ModifierKeys::currentModifiers = press ? ModifierKeys::getCurrentModifiers().withFlags (modifier)
                                           : ModifierKeys::getCurrentModifiers().withoutFlags (modifier);

    return isModifier;
}

enum
{
    KeyPressEventType = 2
};

//=============================== X11 - XInput =================================
#if JUCE_USE_XINPUT
 namespace XInputHelpers
 {
     static MultiTouchMapper<int> currentTouches;

     static std::optional<int> setupXI2 (::Display* display)
     {
         static const auto result = std::invoke ([display]() -> std::optional<int>
         {
             int xinputOpcode, first_event, first_error;
             if (! X11Symbols::getInstance()->xQueryExtension (display, "XInputExtension", &xinputOpcode, &first_event, &first_error))
                 return {};

             int major = 2, minor = 2;
             if (X11Symbols::getInstance()->xiQueryVersion (display, &major, &minor) != Success)
                return {};

             if (std::tuple (major, minor) < std::tuple (2, 2))
                 return {};

             return xinputOpcode;
         });

         return result;
     }

     static void registerForXI2Events (::Display* display, ::Window windowH)
     {
         if (! setupXI2 (display))
             return;

         const auto shouldHandleMouseClicks = std::invoke ([windowH]
         {
             if (auto* peer = getPeerFor (windowH))
                 return (peer->getStyleFlags() & ComponentPeer::windowIgnoresMouseClicks) == 0;

             return true;
         });

         // The slave devices behind a master pointer can report buttons and motion separately, as
         // they do under Xwayland. Selecting on the master devices means that the implicit grab
         // from a button press also covers the motion that follows it.
         unsigned char maskData[XIMaskLen (XI_LASTEVENT)] = {};
         XISetMask (maskData, XI_Motion);

         if (shouldHandleMouseClicks)
         {
             XISetMask (maskData, XI_ButtonPress);
             XISetMask (maskData, XI_ButtonRelease);
             XISetMask (maskData, XI_TouchBegin);
             XISetMask (maskData, XI_TouchUpdate);
             XISetMask (maskData, XI_TouchEnd);
         }

         XIEventMask eventMask;
         eventMask.deviceid = XIAllMasterDevices;
         eventMask.mask_len = sizeof (maskData);
         eventMask.mask = maskData;

         X11Symbols::getInstance()->xiSelectEvents (display, windowH, &eventMask, 1);
         X11Symbols::getInstance()->xFlush (display);
     }

     static std::optional<int> getClientPointer (::Display* display)
     {
         if (! setupXI2 (display))
             return {};

         int deviceId = 0;

         if (! X11Symbols::getInstance()->xiGetClientPointer (display, None, &deviceId))
             return {};

         return deviceId;
     }

     // Whether each device is a touchpad, by device ID
     static std::map<int, bool> touchpads;

     static void registerForDeviceChanges (::Display* display, ::Window root)
     {
         if (! setupXI2 (display))
             return;

         touchpads.clear();

         unsigned char maskData[XIMaskLen (XI_LASTEVENT)] = {};
         XISetMask (maskData, XI_HierarchyChanged);
         XISetMask (maskData, XI_DeviceChanged);

         XIEventMask eventMask;
         eventMask.deviceid = XIAllDevices;
         eventMask.mask_len = sizeof (maskData);
         eventMask.mask = maskData;

         X11Symbols::getInstance()->xiSelectEvents (display, root, &eventMask, 1);
     }

     struct ScrollAxis
     {
         int device, valuator;
         bool isVertical, isTouchpad;
         double increment, position;
     };

     // Positive steps are up and to the left, as in MouseWheelDetails
     struct ScrollSteps
     {
         double x, y;
         bool isSmooth;
     };

     /*  Finds the distance scrolled from the valuators of motion events.

         A valuator holds a running total, which also changes while the pointer is over the windows of
         other clients, so the totals have to be read again whenever the pointer enters a window.
     */
     class ScrollTracker
     {
     public:
         void setAxes (std::vector<ScrollAxis> axesIn, unsigned long serialIn)
         {
             axes = std::move (axesIn);
             serial = serialIn;
         }

         std::optional<ScrollSteps> getSteps (const XIDeviceEvent& event)
         {
             // The totals already include any event that the server sent before they were read
             if (event.serial < serial)
             {
                 lastCounted.reset();
                 return {};
             }

             ScrollSteps result{};
             const auto* value = event.valuators.values;

             for (auto i = 0; i < event.valuators.mask_len * 8; ++i)
             {
                 if (! XIMaskIsSet (event.valuators.mask, i))
                     continue;

                 const auto position = *value++;
                 const auto axis = std::find_if (axes.begin(), axes.end(), [&] (const auto& a)
                 {
                     return a.device == event.sourceid && a.valuator == i;
                 });

                 if (axis == axes.end())
                     continue;

                 const auto steps = (std::exchange (axis->position, position) - position) / axis->increment;
                 (axis->isVertical ? result.y : result.x) += steps;

                 // Xwayland doesn't identify touchpads, so parts of a step are also treated as smooth
                 result.isSmooth |= axis->isTouchpad || ! approximatelyEqual (steps, std::round (steps), absoluteTolerance (0.001));
             }

             if (exactlyEqual (result.x, 0.0) && exactlyEqual (result.y, 0.0))
                 return {};

             lastCounted = std::pair (event.sourceid, event.time);
             return result;
         }

         /*  The server also presses a button for each whole step that a valuator reports. The button
             has the same time as the motion event, but it isn't always flagged as emulated.
         */
         bool isRedundantButton (const XIDeviceEvent& event) const
         {
             return 4 <= event.detail && event.detail <= 7
                    && lastCounted == std::pair (event.sourceid, event.time);
         }

     private:
         std::vector<ScrollAxis> axes;
         unsigned long serial = 0;
         std::optional<std::pair<int, ::Time>> lastCounted;
     };

     static ScrollTracker scrollTracker;

     static bool isTouchpad (::Display* display, int device)
     {
         // libinput adds this property to touchpads
         const auto property = XWindowSystemUtilities::Atoms::getIfExists (display, "libinput Tapping Enabled");

         if (property == None)
             return false;

         // The device may have been removed since it was listed, and Xlib's default handler
         // would end the process
         const auto oldHandler = X11Symbols::getInstance()->xSetErrorHandler ([] (::Display*, XErrorEvent*) { return 0; });
         const ScopeGuard restoreHandler { [&] { X11Symbols::getInstance()->xSetErrorHandler (oldHandler); } };

         Atom type = None;
         int format = 0;
         unsigned long numItems = 0, bytesLeft = 0;
         unsigned char* data = nullptr;

         const auto status = X11Symbols::getInstance()->xiGetProperty (display, device, property, 0, 1, False, XA_INTEGER,
                                                                       &type, &format, &numItems, &bytesLeft, &data);
         const auto scope = makeXFreePtr (data);

         return status == Success && type == XA_INTEGER && numItems != 0;
     }

     static void updateScrollAxes (::Display* display)
     {
         if (! setupXI2 (display))
             return;

         XWindowSystemUtilities::ScopedXLock xLock;

         const auto serial = X11Symbols::getInstance()->xNextRequest (display);

         int numDevices = 0;
         const auto devices = makeDeletedPtr (X11Symbols::getInstance()->xiQueryDevice (display, XIAllDevices, &numDevices),
                                              [] (XIDeviceInfo* info) { X11Symbols::getInstance()->xiFreeDeviceInfo (info); });

         if (devices == nullptr)
             return;

         // The server applies the button mapping to the buttons that it presses for scrolling, but not
         // to the valuators
         unsigned char mapping[] { 1, 2, 3, 4, 5, 6, 7 };
         X11Symbols::getInstance()->xGetPointerMapping (display, mapping, (int) std::size (mapping));

         std::vector<ScrollAxis> axes;

         for (const auto& device : Span { devices.get(), (size_t) numDevices })
         {
             if (device.use != XISlavePointer)
                 continue;

             const auto [touchpad, isNewDevice] = touchpads.try_emplace (device.deviceid);

             if (isNewDevice)
                 touchpad->second = isTouchpad (display, device.deviceid);

             const Span classes { device.classes, (size_t) device.num_classes };

             for (const auto* scrollClass : classes)
             {
                 if (scrollClass->type != XIScrollClass)
                     continue;

                 const auto& scroll = *reinterpret_cast<const XIScrollClassInfo*> (scrollClass);

                 const auto valuator = std::find_if (classes.begin(), classes.end(), [&] (const auto* c)
                 {
                     return c->type == XIValuatorClass && reinterpret_cast<const XIValuatorClassInfo*> (c)->number == scroll.number;
                 });

                 if (valuator == classes.end() || exactlyEqual (scroll.increment, 0.0))
                     continue;

                 const auto isVertical = scroll.scroll_type == XIScrollTypeVertical;
                 const auto firstButton = isVertical ? 4 : 6;
                 const std::pair<int, int> buttons { mapping[firstButton - 1], mapping[firstButton] };
                 const auto isReversed = buttons == std::pair (firstButton + 1, firstButton);

                 // A valuator can't follow any other mapping, so the buttons are used instead
                 if (! isReversed && buttons != std::pair (firstButton, firstButton + 1))
                     continue;

                 axes.push_back ({ device.deviceid,
                                   scroll.number,
                                   isVertical,
                                   touchpad->second,
                                   isReversed ? -scroll.increment : scroll.increment,
                                   reinterpret_cast<const XIValuatorClassInfo*> (*valuator)->value });
             }
         }

         scrollTracker.setAxes (std::move (axes), serial);
     }
 }
#endif

//================================== X11 - Shm =================================
#if JUCE_USE_XSHM
 namespace XSHMHelpers
 {
     static int trappedErrorCode = 0;

     extern "C" int errorTrapHandler (Display*, XErrorEvent* err);
     extern "C" int errorTrapHandler (Display*, XErrorEvent* err)
     {
         trappedErrorCode = err->error_code;
         return 0;
     }

     static bool isShmAvailable (::Display* display)
     {
         static bool isChecked = false;
         static bool isAvailable = false;

         if (! isChecked)
         {
             isChecked = true;

             if (display != nullptr)
             {
                 int major, minor;
                 Bool pixmaps;

                 XWindowSystemUtilities::ScopedXLock xLock;

                 if (X11Symbols::getInstance()->xShmQueryVersion (display, &major, &minor, &pixmaps))
                 {
                     trappedErrorCode = 0;
                     auto oldHandler = X11Symbols::getInstance()->xSetErrorHandler (errorTrapHandler);

                     XShmSegmentInfo segmentInfo;
                     zerostruct (segmentInfo);

                     if (auto* xImage = X11Symbols::getInstance()->xShmCreateImage (display,
                                                                                    X11Symbols::getInstance()->xDefaultVisual (display, X11Symbols::getInstance()->xDefaultScreen (display)),
                                                                                    24, ZPixmap, nullptr, &segmentInfo, 50, 50))
                     {
                         if ((segmentInfo.shmid = shmget (IPC_PRIVATE,
                                                          (size_t) (xImage->bytes_per_line * xImage->height),
                                                          IPC_CREAT | 0777)) >= 0)
                         {
                             segmentInfo.shmaddr = (char*) shmat (segmentInfo.shmid, nullptr, 0);

                             if (segmentInfo.shmaddr != (void*) -1)
                             {
                                 segmentInfo.readOnly = False;
                                 xImage->data = segmentInfo.shmaddr;
                                 X11Symbols::getInstance()->xSync (display, False);

                                 if (X11Symbols::getInstance()->xShmAttach (display, &segmentInfo) != 0)
                                 {
                                     X11Symbols::getInstance()->xShmDetach (display, &segmentInfo);
                                     X11Symbols::getInstance()->xSync (display, False);

                                     isAvailable = true;
                                 }
                             }

                             X11Symbols::getInstance()->xFlush (display);
                             X11Symbols::getInstance()->xDestroyImage (xImage);

                             shmdt (segmentInfo.shmaddr);
                         }

                         shmctl (segmentInfo.shmid, IPC_RMID, nullptr);

                         X11Symbols::getInstance()->xSetErrorHandler (oldHandler);

                         if (trappedErrorCode != 0)
                             isAvailable = false;
                     }
                 }
             }
         }

         return isAvailable;
     }
 }
#endif

//=============================== X11 - Render =================================
#if JUCE_USE_XRENDER
 namespace XRender
 {
     static bool isAvailable (::Display* display)
     {
         int major, minor;
         return X11Symbols::getInstance()->xRenderQueryVersion (display, &major, &minor);
     }

     static bool hasCompositingWindowManager (::Display* display)
     {
         return display != nullptr
                 && X11Symbols::getInstance()->xGetSelectionOwner (display,
                                                                   XWindowSystemUtilities::Atoms::getCreating (display, "_NET_WM_CM_S0")) != 0;
     }

     static XRenderPictFormat* findPictureFormat (::Display* display)
     {
         XWindowSystemUtilities::ScopedXLock xLock;

         if (isAvailable (display))
         {
             if (auto* pictFormat = X11Symbols::getInstance()->xRenderFindStandardFormat (display, PictStandardARGB32))
             {
                 XRenderPictFormat desiredFormat;
                 desiredFormat.type = PictTypeDirect;
                 desiredFormat.depth = 32;

                 desiredFormat.direct.alphaMask = 0xff;
                 desiredFormat.direct.redMask   = 0xff;
                 desiredFormat.direct.greenMask = 0xff;
                 desiredFormat.direct.blueMask  = 0xff;

                 desiredFormat.direct.alpha = 24;
                 desiredFormat.direct.red   = 16;
                 desiredFormat.direct.green = 8;
                 desiredFormat.direct.blue  = 0;

                 pictFormat = X11Symbols::getInstance()->xRenderFindFormat (display,
                                                                            PictFormatType | PictFormatDepth
                                                                             | PictFormatRedMask | PictFormatRed
                                                                             | PictFormatGreenMask | PictFormatGreen
                                                                             | PictFormatBlueMask | PictFormatBlue
                                                                             | PictFormatAlphaMask | PictFormatAlpha,
                                                                            &desiredFormat,
                                                                            0);

                 return pictFormat;
             }
         }

         return nullptr;
     }
 }
#endif

//================================ X11 - Visuals ===============================
namespace Visuals
{
    static Visual* findVisualWithDepth (::Display* display, int desiredDepth)
    {
        XWindowSystemUtilities::ScopedXLock xLock;

        Visual* visual = nullptr;
        int numVisuals = 0;
        auto desiredMask = VisualNoMask;
        XVisualInfo desiredVisual;

        desiredVisual.screen = X11Symbols::getInstance()->xDefaultScreen (display);
        desiredVisual.depth = desiredDepth;

        desiredMask = VisualScreenMask | VisualDepthMask;

        if (desiredDepth == 32)
        {
            desiredVisual.c_class    = TrueColor;
            desiredVisual.red_mask   = 0x00FF0000;
            desiredVisual.green_mask = 0x0000FF00;
            desiredVisual.blue_mask  = 0x000000FF;
            desiredVisual.bits_per_rgb = 8;

            desiredMask |= VisualClassMask;
            desiredMask |= VisualRedMaskMask;
            desiredMask |= VisualGreenMaskMask;
            desiredMask |= VisualBlueMaskMask;
            desiredMask |= VisualBitsPerRGBMask;
        }

        if (auto xvinfos = makeXFreePtr (X11Symbols::getInstance()->xGetVisualInfo (display, desiredMask, &desiredVisual, &numVisuals)))
        {
            for (int i = 0; i < numVisuals; i++)
            {
                if (xvinfos.get()[i].depth == desiredDepth)
                {
                    visual = xvinfos.get()[i].visual;
                    break;
                }
            }
        }

        return visual;
    }

    static Visual* findVisualFormat (::Display* display, int desiredDepth, int& matchedDepth)
    {
        Visual* visual = nullptr;

        if (desiredDepth == 32)
        {
           #if JUCE_USE_XSHM
            if (XSHMHelpers::isShmAvailable (display))
            {
               #if JUCE_USE_XRENDER
                if (XRender::isAvailable (display))
                {
                    if (XRender::findPictureFormat (display) != nullptr)
                    {
                        int numVisuals = 0;
                        XVisualInfo desiredVisual;
                        desiredVisual.screen = X11Symbols::getInstance()->xDefaultScreen (display);
                        desiredVisual.depth = 32;
                        desiredVisual.bits_per_rgb = 8;

                        if (auto xvinfos = makeXFreePtr (X11Symbols::getInstance()->xGetVisualInfo (display,
                                                                                                    VisualScreenMask | VisualDepthMask | VisualBitsPerRGBMask,
                                                                                                    &desiredVisual, &numVisuals)))
                        {
                            for (int i = 0; i < numVisuals; ++i)
                            {
                                auto pictVisualFormat = X11Symbols::getInstance()->xRenderFindVisualFormat (display, xvinfos.get()[i].visual);

                                if (pictVisualFormat != nullptr
                                     && pictVisualFormat->type == PictTypeDirect
                                     && pictVisualFormat->direct.alphaMask)
                                {
                                    visual = xvinfos.get()[i].visual;
                                    matchedDepth = 32;
                                    break;
                                }
                            }
                        }
                    }
                }
               #endif
                if (visual == nullptr)
                {
                    visual = findVisualWithDepth (display, 32);

                    if (visual != nullptr)
                        matchedDepth = 32;
                }
            }
           #endif
        }

        if (visual == nullptr && desiredDepth >= 24)
        {
            visual = findVisualWithDepth (display, 24);

            if (visual != nullptr)
                matchedDepth = 24;
        }

        if (visual == nullptr && desiredDepth >= 16)
        {
            visual = findVisualWithDepth (display, 16);

            if (visual != nullptr)
                matchedDepth = 16;
        }

        return visual;
    }
}

//================================= X11 - Bitmap ===============================
class XBitmapImage final : public ImagePixelData
{
public:
    explicit XBitmapImage (XImage* image)
        : ImagePixelData (image->depth == 24 ? Image::RGB : Image::ARGB, image->width, image->height),
          xImage (image),
          imageDepth ((unsigned int) xImage->depth)
    {
        pixelStride = xImage->bits_per_pixel / 8;
        lineStride = xImage->bytes_per_line;
        imageData = reinterpret_cast<uint8*> (xImage->data);
    }

    XBitmapImage (Image::PixelFormat format, int w, int h,
                  bool clearImage, unsigned int imageDepth_, Visual* visual)
        : ImagePixelData (format, w, h),
          imageDepth (imageDepth_)
    {
        jassert (format == Image::RGB || format == Image::ARGB);

        pixelStride = (format == Image::RGB) ? 3 : 4;
        lineStride = ((w * pixelStride + 3) & ~3);

        XWindowSystemUtilities::ScopedXLock xLock;

       #if JUCE_USE_XSHM
        usingXShm = false;

        if ((imageDepth > 16) && XSHMHelpers::isShmAvailable (display))
        {
            zerostruct (segmentInfo);

            segmentInfo.shmid = -1;
            segmentInfo.shmaddr = (char *) -1;
            segmentInfo.readOnly = False;

            xImage.reset (X11Symbols::getInstance()->xShmCreateImage (display, visual, imageDepth, ZPixmap, nullptr,
                                                                      &segmentInfo, (unsigned int) w, (unsigned int) h));

            if (xImage != nullptr)
            {
                if ((segmentInfo.shmid = shmget (IPC_PRIVATE,
                                                 (size_t) (xImage->bytes_per_line * xImage->height),
                                                 IPC_CREAT | 0777)) >= 0)
                {
                    if (segmentInfo.shmid != -1)
                    {
                        segmentInfo.shmaddr = (char*) shmat (segmentInfo.shmid, nullptr, 0);

                        if (segmentInfo.shmaddr != (void*) -1)
                        {
                            segmentInfo.readOnly = False;

                            xImage->data = segmentInfo.shmaddr;
                            imageData = (uint8*) segmentInfo.shmaddr;

                            if (X11Symbols::getInstance()->xShmAttach (display, &segmentInfo) != 0)
                                usingXShm = true;
                            else
                                jassertfalse;
                        }
                        else
                        {
                            shmctl (segmentInfo.shmid, IPC_RMID, nullptr);
                        }
                    }
                }
            }
        }

        if (! isUsingXShm())
       #endif
        {
            imageDataAllocated.allocate ((size_t) (lineStride * h), format == Image::ARGB && clearImage);
            imageData = imageDataAllocated;

            xImage.reset ((XImage*) ::calloc (1, sizeof (XImage)));

            xImage->width = w;
            xImage->height = h;
            xImage->xoffset = 0;
            xImage->format = ZPixmap;
            xImage->data = (char*) imageData;
            xImage->byte_order = X11Symbols::getInstance()->xImageByteOrder (display);
            xImage->bitmap_unit = X11Symbols::getInstance()->xBitmapUnit (display);
            xImage->bitmap_bit_order = X11Symbols::getInstance()->xBitmapBitOrder (display);
            xImage->bitmap_pad = 32;
            xImage->depth = pixelStride * 8;
            xImage->bytes_per_line = lineStride;
            xImage->bits_per_pixel = pixelStride * 8;
            xImage->red_mask   = 0x00FF0000;
            xImage->green_mask = 0x0000FF00;
            xImage->blue_mask  = 0x000000FF;

            if (imageDepth == 16)
            {
                int pixStride = 2;
                auto stride = ((w * pixStride + 3) & ~3);

                imageData16Bit.malloc (stride * h);
                xImage->data = imageData16Bit;
                xImage->bitmap_pad = 16;
                xImage->depth = pixStride * 8;
                xImage->bytes_per_line = stride;
                xImage->bits_per_pixel = pixStride * 8;
                xImage->red_mask   = visual->red_mask;
                xImage->green_mask = visual->green_mask;
                xImage->blue_mask  = visual->blue_mask;
            }

            if (! X11Symbols::getInstance()->xInitImage (xImage.get()))
                jassertfalse;
        }
    }

    ~XBitmapImage() override
    {
        XWindowSystemUtilities::ScopedXLock xLock;

        if (gc != None)
            X11Symbols::getInstance()->xFreeGC (display, gc);

       #if JUCE_USE_XSHM
        if (isUsingXShm())
        {
            X11Symbols::getInstance()->xShmDetach (display, &segmentInfo);

            X11Symbols::getInstance()->xFlush (display);

            shmdt (segmentInfo.shmaddr);
            shmctl (segmentInfo.shmid, IPC_RMID, nullptr);
        }
        else
       #endif
        {
            xImage->data = nullptr;
        }
    }

    std::unique_ptr<LowLevelGraphicsContext> createLowLevelContext() override
    {
        sendDataChangeMessage();
        return std::make_unique<LowLevelGraphicsSoftwareRenderer> (Image (this));
    }

    void initialiseBitmapData (Image::BitmapData& bitmap, int x, int y,
                               Image::BitmapData::ReadWriteMode mode) override
    {
        const auto offset = (size_t) (x * pixelStride + y * lineStride);
        bitmap.data = imageData + offset;
        bitmap.size = (size_t) (lineStride * height) - offset;
        bitmap.pixelFormat = pixelFormat;
        bitmap.lineStride = lineStride;
        bitmap.pixelStride = pixelStride;

        if (mode != Image::BitmapData::readOnly)
            sendDataChangeMessage();
    }

    ImagePixelData::Ptr clone() override
    {
        jassertfalse;
        return nullptr;
    }

    std::unique_ptr<ImageType> createType() const override     { return std::make_unique<NativeImageType>(); }

    void blitToWindow (::Window window, int dx, int dy, unsigned int dw, unsigned int dh, int sx, int sy)
    {
        XWindowSystemUtilities::ScopedXLock xLock;

       #if JUCE_USE_XSHM
        if (isUsingXShm())
            XWindowSystem::getInstance()->addPendingPaintForWindow (window);
       #endif

        if (gc == None)
        {
            XGCValues gcvalues;
            gcvalues.foreground = None;
            gcvalues.background = None;
            gcvalues.function = GXcopy;
            gcvalues.plane_mask = AllPlanes;
            gcvalues.clip_mask = None;
            gcvalues.graphics_exposures = False;

            gc = X11Symbols::getInstance()->xCreateGC (display, window,
                                                       GCBackground | GCForeground | GCFunction | GCPlaneMask | GCClipMask | GCGraphicsExposures,
                                                       &gcvalues);
        }

        if (imageDepth == 16)
        {
            auto rMask   = (uint32) xImage->red_mask;
            auto gMask   = (uint32) xImage->green_mask;
            auto bMask   = (uint32) xImage->blue_mask;
            auto rShiftL = (uint32) jmax (0,  getShiftNeeded (rMask));
            auto rShiftR = (uint32) jmax (0, -getShiftNeeded (rMask));
            auto gShiftL = (uint32) jmax (0,  getShiftNeeded (gMask));
            auto gShiftR = (uint32) jmax (0, -getShiftNeeded (gMask));
            auto bShiftL = (uint32) jmax (0,  getShiftNeeded (bMask));
            auto bShiftR = (uint32) jmax (0, -getShiftNeeded (bMask));

            Image::BitmapData srcData (Image (this), Image::BitmapData::readOnly);

            for (int y = sy; y < sy + (int) dh; ++y)
            {
                auto* p = srcData.getPixelPointer (sx, y);

                for (int x = sx; x < sx + (int) dw; ++x)
                {
                    auto* pixel = (PixelRGB*) p;
                    p += srcData.pixelStride;

                    X11Symbols::getInstance()->xPutPixel (xImage.get(), x, y,
                                                              (((((uint32) pixel->getRed())   << rShiftL) >> rShiftR) & rMask)
                                                            | (((((uint32) pixel->getGreen()) << gShiftL) >> gShiftR) & gMask)
                                                            | (((((uint32) pixel->getBlue())  << bShiftL) >> bShiftR) & bMask));
                }
            }
        }

        // blit results to screen
       #if JUCE_USE_XSHM
        if (isUsingXShm())
            X11Symbols::getInstance()->xShmPutImage (display, (::Drawable) window, gc, xImage.get(), sx, sy, dx, dy, dw, dh, True);
        else
       #endif
            X11Symbols::getInstance()->xPutImage (display, (::Drawable) window, gc, xImage.get(), sx, sy, dx, dy, dw, dh);
    }

    #if JUCE_USE_XSHM
     bool isUsingXShm() const noexcept       { return usingXShm; }
    #endif

private:
    //==============================================================================
    struct Deleter
    {
        void operator() (XImage* img) const noexcept
        {
            X11Symbols::getInstance()->xDestroyImage (img);
        }
    };

    std::unique_ptr<XImage, Deleter> xImage;
    const unsigned int imageDepth;
    HeapBlock<uint8> imageDataAllocated;
    HeapBlock<char> imageData16Bit;
    int pixelStride, lineStride;
    uint8* imageData = nullptr;
    GC gc = None;
    ::Display* display = XWindowSystem::getInstance()->getDisplay();

   #if JUCE_USE_XSHM
    XShmSegmentInfo segmentInfo;
    bool usingXShm;
   #endif

    static int getShiftNeeded (const uint32 mask) noexcept
    {
        for (int i = 32; --i >= 0;)
            if (((mask >> i) & 1) != 0)
                return i - 7;

        jassertfalse;
        return 0;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XBitmapImage)
};

//=============================== X11 - Displays ===============================
namespace DisplayHelpers
{
    static double getDisplayDPI (::Display* display, int index)
    {
        auto widthMM  = X11Symbols::getInstance()->xDisplayWidthMM  (display, index);
        auto heightMM = X11Symbols::getInstance()->xDisplayHeightMM (display, index);

        if (widthMM > 0 && heightMM > 0)
            return (((X11Symbols::getInstance()->xDisplayWidth (display, index) * 25.4) / widthMM)
                    + ((X11Symbols::getInstance()->xDisplayHeight (display, index) * 25.4) / heightMM)) / 2.0;

        return 96.0;
    }

    static double getDisplayScale (const String& name, double dpi)
    {
        if (auto* xSettings = XWindowSystem::getInstance()->getXSettings())
        {
            auto windowScalingFactorSetting = xSettings->getSetting (XWindowSystem::getWindowScalingFactorSettingName());

            if (windowScalingFactorSetting.isValid()
                && windowScalingFactorSetting.integerValue > 0)
            {
                return (double) windowScalingFactorSetting.integerValue;
            }
        }

        if (name.isNotEmpty())
        {
            // Ubuntu and derived distributions now save a per-display scale factor as a configuration
            // variable. This can be changed in the Monitor system settings panel.
            ChildProcess dconf;

            if (File ("/usr/bin/dconf").existsAsFile()
                && dconf.start ("/usr/bin/dconf read /com/ubuntu/user-interface/scale-factor", ChildProcess::wantStdOut))
            {
                if (dconf.waitForProcessToFinish (200))
                {
                    auto jsonOutput = dconf.readAllProcessOutput().replaceCharacter ('\'', '"');

                    if (dconf.getExitCode() == 0 && jsonOutput.isNotEmpty())
                    {
                        auto jsonVar = JSON::parse (jsonOutput);

                        if (auto* object = jsonVar.getDynamicObject())
                        {
                            auto scaleFactorVar = object->getProperty (name);

                            if (! scaleFactorVar.isVoid())
                            {
                                auto scaleFactor = ((double) scaleFactorVar) / 8.0;

                                if (scaleFactor > 0.0)
                                    return scaleFactor;
                            }
                        }
                    }
                }
            }
        }

        {
            // Other gnome based distros now use gsettings for a global scale factor
            ChildProcess gsettings;

            if (File ("/usr/bin/gsettings").existsAsFile()
                && gsettings.start ("/usr/bin/gsettings get org.gnome.desktop.interface scaling-factor", ChildProcess::wantStdOut))
            {
                if (gsettings.waitForProcessToFinish (200))
                {
                    auto gsettingsOutput = StringArray::fromTokens (gsettings.readAllProcessOutput(), true);

                    if (gsettingsOutput.size() >= 2 && gsettingsOutput[1].length() > 0)
                    {
                        auto scaleFactor = gsettingsOutput[1].getDoubleValue();

                        if (scaleFactor > 0.0)
                            return scaleFactor;

                        return 1.0;
                    }
                }
            }
        }

        // If no scale factor is set by GNOME or Ubuntu then calculate from monitor dpi
        // We use the same approach as chromium which simply divides the dpi by 96
        // and then rounds the result
        return round (dpi / 96.0);
    }

   #if JUCE_USE_XINERAMA
    static Array<XineramaScreenInfo> xineramaQueryDisplays (::Display* display)
    {
        int major_opcode, first_event, first_error;

        if (X11Symbols::getInstance()->xQueryExtension (display, "XINERAMA", &major_opcode, &first_event, &first_error)
            && (X11Symbols::getInstance()->xineramaIsActive (display) != 0))
        {
            int numScreens;

            if (auto xinfo = makeXFreePtr (X11Symbols::getInstance()->xineramaQueryScreens (display, &numScreens)))
                return { xinfo.get(), numScreens };
        }

        return {};
    }
   #endif
}

//=============================== X11 - Pixmap =================================
namespace PixmapHelpers
{
    static Pixmap createColourPixmapFromImage (::Display* display, const Image& image)
    {
        XWindowSystemUtilities::ScopedXLock xLock;

        auto width  = (unsigned int) image.getWidth();
        auto height = (unsigned int) image.getHeight();
        HeapBlock<uint32> colour (width * height);
        int index = 0;

        for (int y = 0; y < (int) height; ++y)
            for (int x = 0; x < (int) width; ++x)
                colour[index++] = image.getPixelAt (x, y).getARGB();

        auto ximage = makeXFreePtr (X11Symbols::getInstance()->xCreateImage (display, (Visual*) CopyFromParent, 24, ZPixmap,
                                                                             0, reinterpret_cast<const char*> (colour.getData()),
                                                                             width, height, 32, 0));

        auto pixmap = X11Symbols::getInstance()->xCreatePixmap (display,
                                                                X11Symbols::getInstance()->xDefaultRootWindow (display),
                                                                width, height, 24);

        XValueHolder<GC> gc (X11Symbols::getInstance()->xCreateGC (display, pixmap, 0, nullptr),
                             [&display] (GC& g) { X11Symbols::getInstance()->xFreeGC (display, g); });
        X11Symbols::getInstance()->xPutImage (display, pixmap, gc.value, ximage.get(), 0, 0, 0, 0, width, height);

        return pixmap;
    }

    static Pixmap createMaskPixmapFromImage (::Display* display, const Image& image)
    {
        XWindowSystemUtilities::ScopedXLock xLock;

        auto width  = (unsigned int) image.getWidth();
        auto height = (unsigned int) image.getHeight();
        auto stride = (width + 7) >> 3;
        HeapBlock<char> mask;
        mask.calloc (stride * height);

        auto msbfirst = (X11Symbols::getInstance()->xBitmapBitOrder (display) == MSBFirst);

        for (unsigned int y = 0; y < height; ++y)
        {
            for (unsigned int x = 0; x < width; ++x)
            {
                auto bit = (char) (1 << (msbfirst ? (7 - (x & 7)) : (x & 7)));
                auto offset = y * stride + (x >> 3);

                if (image.getPixelAt ((int) x, (int) y).getAlpha() >= 128)
                    mask[offset] |= bit;
            }
        }

        return X11Symbols::getInstance()->xCreatePixmapFromBitmapData (display, X11Symbols::getInstance()->xDefaultRootWindow (display),
                                                                       mask.getData(), width, height, 1, 0, 1);
    }
}

//=============================== X11 - Clipboard ==============================
namespace ClipboardHelpers
{
    //==============================================================================
    // Read the content of a window property as either a locale-dependent string or an utf8 string
    // works only for strings shorter than 1000000 bytes
    static String readWindowProperty (::Display* display, Window window, Atom atom)
    {
        if (display != nullptr)
        {
            XWindowSystemUtilities::GetXProperty prop (display, window, atom, 0L, 100000, false, AnyPropertyType);

            if (prop.success)
            {
                if (prop.actualType == XWindowSystem::getInstance()->getAtoms().utf8String && prop.actualFormat == 8)
                    return String::fromUTF8 ((const char*) prop.data, (int) prop.numItems);

                if (prop.actualType == XA_STRING && prop.actualFormat == 8)
                    return String ((const char*) prop.data, prop.numItems);
            }
        }

        return {};
    }

    //==============================================================================
    // Send a SelectionRequest to the window owning the selection and waits for its answer (with a timeout) */
    static bool requestSelectionContent (::Display* display, String& selectionContent, Atom selection, Atom requestedFormat)
    {
        auto property_name = X11Symbols::getInstance()->xInternAtom (display, "JUCE_SEL", false);

        // The selection owner will be asked to set the JUCE_SEL property on the
        // juce_messageWindowHandle with the selection content
        X11Symbols::getInstance()->xConvertSelection (display, selection, requestedFormat, property_name,
                                                      juce_messageWindowHandle, CurrentTime);

        int count = 50; // will wait at most for 200 ms

        while (--count >= 0)
        {
            XEvent event;

            if (X11Symbols::getInstance()->xCheckTypedWindowEvent (display, juce_messageWindowHandle, SelectionNotify, &event))
            {
                if (event.xselection.property == property_name)
                {
                    jassert (event.xselection.requestor == juce_messageWindowHandle);

                    selectionContent = readWindowProperty (display, event.xselection.requestor, event.xselection.property);
                    return true;
                }

                return false;  // the format we asked for was denied (event.xselection.property == None)
            }

            // not very elegant, we could do a select() or something like that;
            // however, clipboard content requesting is inherently slow on x11, it
            // often takes 50ms or more so
            Thread::sleep (4);
        }

        return false;
    }

    //==============================================================================
    // Called from the event loop in juce_Messaging_linux in response to SelectionRequest events
    static void handleSelection (XSelectionRequestEvent& evt)
    {
        // the selection content is sent to the target window as a window property
        XSelectionEvent reply;
        reply.type = SelectionNotify;
        reply.display = evt.display;
        reply.requestor = evt.requestor;
        reply.selection = evt.selection;
        reply.target = evt.target;
        reply.property = None; // == "fail"
        reply.time = evt.time;

        HeapBlock<char> data;
        int propertyFormat = 0;
        size_t numDataItems = 0;

        const auto& atoms = XWindowSystem::getInstance()->getAtoms();

        if (evt.selection == XA_PRIMARY || evt.selection == atoms.clipboard)
        {
            if (evt.target == XA_STRING || evt.target == atoms.utf8String)
            {
                auto localContent = XWindowSystem::getInstance()->getLocalClipboardContent();

                // Translate to utf8
                numDataItems = localContent.getNumBytesAsUTF8();
                auto numBytesRequiredToStore = numDataItems + 1;
                data.calloc (numBytesRequiredToStore);
                localContent.copyToUTF8 (data, numBytesRequiredToStore);
                propertyFormat = 8;   // bits per item
            }
            else if (evt.target == atoms.targets)
            {
                // Another application wants to know what we are able to send

                numDataItems = 2;
                data.calloc (numDataItems * sizeof (Atom));

                // Atoms are flagged as 32-bit irrespective of sizeof (Atom)
                propertyFormat = 32;

                auto* dataAtoms = unalignedPointerCast<Atom*> (data.getData());

                dataAtoms[0] = atoms.utf8String;
                dataAtoms[1] = XA_STRING;

                evt.target = XA_ATOM;
            }
        }
        else
        {
            DBG ("requested unsupported clipboard");
        }

        if (data != nullptr)
        {
            const size_t maxReasonableSelectionSize = 1000000;

            // for very big chunks of data, we should use the "INCR" protocol , which is a pain in the *ss
            if (evt.property != None && numDataItems < maxReasonableSelectionSize)
            {
                X11Symbols::getInstance()->xChangeProperty (evt.display, evt.requestor,
                                                            evt.property, evt.target,
                                                            propertyFormat, PropModeReplace,
                                                            reinterpret_cast<const unsigned char*> (data.getData()), (int) numDataItems);
                reply.property = evt.property; // " == success"
            }
        }

        X11Symbols::getInstance()->xSendEvent (evt.display, evt.requestor, 0, NoEventMask, (XEvent*) &reply);
    }
}

//==============================================================================
ComponentPeer* getPeerFor (::Window windowH)
{
    if (windowH == 0)
        return nullptr;

    if (auto* display = XWindowSystem::getInstance()->getDisplay())
    {
        XWindowSystemUtilities::ScopedXLock xLock;

        if (XPointer peer = nullptr;
            X11Symbols::getInstance()->xFindContext (display,
                                                     static_cast<XID> (windowH),
                                                     windowHandleXContext,
                                                     &peer) == 0)
        {
            return unalignedPointerCast<ComponentPeer*> (peer);
        }
    }

    return nullptr;
}

//==============================================================================
static std::unordered_map<X11ComponentPeer*, X11DragState> dragAndDropStateMap;

XWindowSystem::XWindowSystem()
{
    xIsAvailable = X11Symbols::getInstance()->loadAllSymbols();

    if (! xIsAvailable)
        return;

    if (JUCEApplicationBase::isStandaloneApp())
    {
        // Initialise xlib for multiple thread support
        static bool initThreadCalled = false;

        if (! initThreadCalled)
        {
            if (! X11Symbols::getInstance()->xInitThreads())
            {
                // This is fatal!  Print error and closedown
                Logger::outputDebugString ("Failed to initialise xlib thread support.");
                Process::terminate();

                return;
            }

            initThreadCalled = true;
        }

        X11ErrorHandling::installXErrorHandlers();
    }

    if (! initialiseXDisplay())
    {
        if (JUCEApplicationBase::isStandaloneApp())
            X11ErrorHandling::removeXErrorHandlers();

        X11Symbols::deleteInstance();
        xIsAvailable = false;
    }
}

XWindowSystem::~XWindowSystem()
{
    if (xIsAvailable)
    {
        destroyXDisplay();

        if (JUCEApplicationBase::isStandaloneApp())
            X11ErrorHandling::removeXErrorHandlers();
    }

    X11Symbols::deleteInstance();
    clearSingletonInstance();
}

//==============================================================================
static int getAllEventsMask (bool ignoresMouseClicks)
{
    return NoEventMask | KeyPressMask | KeyReleaseMask
             | EnterWindowMask | LeaveWindowMask | PointerMotionMask | KeymapStateMask
             | ExposureMask | StructureNotifyMask | FocusChangeMask | PropertyChangeMask
             | (ignoresMouseClicks ? 0 : (ButtonPressMask | ButtonReleaseMask));
}

::Window XWindowSystem::createWindow (::Window parentToAddTo, X11ComponentPeer* peer)
{
    if (! xIsAvailable)
    {
        // can't open a window on a system that doesn't have X11 installed!
        jassertfalse;
        return 0;
    }

    auto styleFlags = peer->getStyleFlags();

    XWindowSystemUtilities::ScopedXLock xLock;

    auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));

    auto visualAndDepth = displayVisuals->getBestVisualForWindow ((styleFlags & ComponentPeer::windowIsSemiTransparent) != 0);

    auto colormap = X11Symbols::getInstance()->xCreateColormap (display, root, visualAndDepth.visual, AllocNone);
    X11Symbols::getInstance()->xInstallColormap (display, colormap);

    // Set up the window attributes
    XSetWindowAttributes swa;
    swa.border_pixel = 0;
    swa.background_pixmap = None;
    swa.colormap = colormap;
    swa.override_redirect = ((styleFlags & ComponentPeer::windowIsTemporary) != 0) ? True : False;
    swa.event_mask = getAllEventsMask (styleFlags & ComponentPeer::windowIgnoresMouseClicks);

    auto windowH = X11Symbols::getInstance()->xCreateWindow (display, parentToAddTo != 0 ? parentToAddTo : root,
                                                             0, 0, 1, 1,
                                                             0, visualAndDepth.depth, InputOutput, visualAndDepth.visual,
                                                             CWBorderPixel | CWColormap | CWBackPixmap | CWEventMask | CWOverrideRedirect,
                                                             &swa);

    // Set the window context to identify the window handle object
    if (! peer->setWindowAssociation (windowH))
    {
        // Failed
        jassertfalse;

        Logger::outputDebugString ("Failed to create context information for window.\n");
        X11Symbols::getInstance()->xDestroyWindow (display, windowH);

        return 0;
    }

    // A window that ignores mouse clicks must also let pointer events through to whatever
    // is beneath it, as it does on the other platforms. Deselecting the events is not
    // enough for that: X would deliver them to the window's ancestors, not to the window
    // below it, so the window is given an empty input shape instead.
    if ((styleFlags & ComponentPeer::windowIgnoresMouseClicks) != 0)
    {
        int eventBase = 0, errorBase = 0;

        if (X11Symbols::getInstance()->xShapeQueryExtension (display, &eventBase, &errorBase))
            X11Symbols::getInstance()->xShapeCombineRectangles (display, windowH, ShapeInput, 0, 0, nullptr, 0, ShapeSet, Unsorted);
    }

    // Set window manager hints
    if (auto wmHints = makeXFreePtr (X11Symbols::getInstance()->xAllocWMHints()))
    {
        wmHints->flags = InputHint | StateHint;
        wmHints->input = True;
        wmHints->initial_state = NormalState;
        X11Symbols::getInstance()->xSetWMHints (display, windowH, wmHints.get());
    }

    // Set class hint
    if (auto* app = JUCEApplicationBase::getInstance())
    {
        if (auto classHint = makeXFreePtr (X11Symbols::getInstance()->xAllocClassHint()))
        {
            auto appName = app->getApplicationName();
            classHint->res_name  = (char*) appName.getCharPointer().getAddress();
            classHint->res_class = (char*) appName.getCharPointer().getAddress();

            X11Symbols::getInstance()->xSetClassHint (display, windowH, classHint.get());
        }
    }

    // Set the window type
    setWindowType (windowH, styleFlags);

    // Define decoration
    if ((styleFlags & ComponentPeer::windowHasTitleBar) == 0)
        removeWindowDecorations (windowH);
    else
        addWindowButtons (windowH, styleFlags);

    // Associate the PID, allowing to be shut down when something goes wrong
    auto pid = (unsigned long) getpid();
    xchangeProperty (windowH, atoms.pid, XA_CARDINAL, 32, &pid, 1);

    // Set window manager protocols
    xchangeProperty (windowH, atoms.protocols, XA_ATOM, 32, atoms.protocolList, 2);

    // Set drag and drop flags
    xchangeProperty (windowH, atoms.XdndTypeList, XA_ATOM, 32, atoms.allowedMimeTypes, numElementsInArray (atoms.allowedMimeTypes));
    xchangeProperty (windowH, atoms.XdndActionList, XA_ATOM, 32, atoms.allowedActions, numElementsInArray (atoms.allowedActions));
    xchangeProperty (windowH, atoms.XdndActionDescription, XA_STRING, 8, "", 0);

    auto dndVersion = XWindowSystemUtilities::Atoms::DndVersion;
    xchangeProperty (windowH, atoms.XdndAware, XA_ATOM, 32, &dndVersion, 1);

    unsigned long info[2] = { 0, 1 };
    xchangeProperty (windowH, atoms.XembedInfo, atoms.XembedInfo, 32, (unsigned char*) info, 2);

   #if JUCE_USE_XINPUT
    XInputHelpers::registerForXI2Events (display, windowH);
   #endif

    return windowH;
}

void XWindowSystem::destroyWindow (::Window windowH)
{
    auto* peer = dynamic_cast<X11ComponentPeer*> (getPeerFor (windowH));

    if (peer == nullptr)
    {
        jassertfalse;
        return;
    }

   #if JUCE_X11_SUPPORTS_XEMBED
    juce_handleXEmbedEvent (peer, nullptr);
   #endif

    deleteIconPixmaps (windowH);
    dragAndDropStateMap.erase (peer);

    XWindowSystemUtilities::ScopedXLock xLock;

    peer->clearWindowAssociation();

    X11Symbols::getInstance()->xDestroyWindow (display, windowH);

    // Wait for it to complete and then remove any events for this
    // window from the event queue.
    X11Symbols::getInstance()->xSync (display, false);

    XEvent event;
    while (X11Symbols::getInstance()->xCheckWindowEvent (display, windowH,
                                                         getAllEventsMask (peer->getStyleFlags() & ComponentPeer::windowIgnoresMouseClicks),
                                                         &event) == True)
    {}

   #if JUCE_USE_XSHM
    if (XSHMHelpers::isShmAvailable (display))
        shmPaintsPendingMap.erase (windowH);
   #endif

   #if JUCE_USE_XINPUT
    XInputHelpers::currentTouches.deleteAllTouchesForPeer (peer);
   #endif
}

//==============================================================================
void XWindowSystem::setTransientFor (::Window windowH, ::Window parentWindow) const
{
    jassert (windowH != 0);
    XWindowSystemUtilities::ScopedXLock xLock;

    if (parentWindow != 0)
        X11Symbols::getInstance()->xSetTransientForHint (display, windowH, parentWindow);
    else
        X11Symbols::getInstance()->xDeleteProperty (display, windowH, XA_WM_TRANSIENT_FOR);
}

::Window XWindowSystem::getTransientFor (::Window windowH) const
{
    jassert (windowH != 0);
    XWindowSystemUtilities::ScopedXLock xLock;
    XWindowSystemUtilities::GetXProperty prop (display, windowH, XA_WM_TRANSIENT_FOR, 0, 1, false, XA_WINDOW);

    return prop.success && prop.numItems > 0 ? *reinterpret_cast<const ::Window*> (prop.data) : 0;
}

void XWindowSystem::setTitle (::Window windowH, const String& title) const
{
    jassert (windowH != 0);

    XTextProperty nameProperty{};
    char* strings[] = { const_cast<char*> (title.toRawUTF8()) };

    XWindowSystemUtilities::ScopedXLock xLock;

    if (X11Symbols::getInstance()->xutf8TextListToTextProperty (display,
                                                                strings,
                                                                numElementsInArray (strings),
                                                                XUTF8StringStyle,
                                                                &nameProperty) >= 0)
    {
        X11Symbols::getInstance()->xSetWMName (display, windowH, &nameProperty);
        X11Symbols::getInstance()->xSetWMIconName (display, windowH, &nameProperty);

        X11Symbols::getInstance()->xFree (nameProperty.value);
    }
}


void XWindowSystem::setIcon (::Window windowH, const Image& newIcon) const
{
    jassert (windowH != 0);

    auto dataSize = newIcon.getWidth() * newIcon.getHeight() + 2;
    HeapBlock<unsigned long> data (dataSize);

    int index = 0;
    data[index++] = (unsigned long) newIcon.getWidth();
    data[index++] = (unsigned long) newIcon.getHeight();

    for (int y = 0; y < newIcon.getHeight(); ++y)
        for (int x = 0; x < newIcon.getWidth(); ++x)
            data[index++] = (unsigned long) newIcon.getPixelAt (x, y).getARGB();

    XWindowSystemUtilities::ScopedXLock xLock;
    xchangeProperty (windowH, XWindowSystemUtilities::Atoms::getCreating (display, "_NET_WM_ICON"),
                     XA_CARDINAL, 32, data.getData(), dataSize);

    deleteIconPixmaps (windowH);

    auto wmHints = makeXFreePtr (X11Symbols::getInstance()->xGetWMHints (display, windowH));

    if (wmHints == nullptr)
        wmHints = makeXFreePtr (X11Symbols::getInstance()->xAllocWMHints());

    if (wmHints != nullptr)
    {
        wmHints->flags |= IconPixmapHint | IconMaskHint;
        wmHints->icon_pixmap = PixmapHelpers::createColourPixmapFromImage (display, newIcon);
        wmHints->icon_mask = PixmapHelpers::createMaskPixmapFromImage (display, newIcon);

        X11Symbols::getInstance()->xSetWMHints (display, windowH, wmHints.get());
    }

    X11Symbols::getInstance()->xSync (display, False);
}

void XWindowSystem::setVisible (::Window windowH, bool shouldBeVisible) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::ScopedXLock xLock;

    if (shouldBeVisible)
        X11Symbols::getInstance()->xMapWindow (display, windowH);
    else
        X11Symbols::getInstance()->xUnmapWindow (display, windowH);
}

std::optional<unsigned long> XWindowSystem::setBounds (::Window windowH, Rectangle<int> newBounds, bool isFullScreen) const
{
    jassert (windowH != 0);

    if (auto* peer = getPeerFor (windowH))
    {
        if (peer->isFullScreen() && ! isFullScreen)
            setFullScreenState (*peer, false);

        updateSizeHints (windowH, *peer, newBounds);

        const auto nativeWindowBorder = std::invoke ([&]() -> BorderSize<int>
        {
            if (const auto& frameSize = peer->getFrameSizeIfPresent())
                return frameSize->multipliedBy (peer->getPlatformScaleFactor());

            return {};
        });

        const XWindowSystemUtilities::ScopedXLock xLock;
        const auto serial = X11Symbols::getInstance()->xNextRequest (display);
        X11Symbols::getInstance()->xMoveResizeWindow (display, windowH,
                                                      newBounds.getX() - nativeWindowBorder.getLeft(),
                                                      newBounds.getY() - nativeWindowBorder.getTop(),
                                                      (unsigned int) newBounds.getWidth(),
                                                      (unsigned int) newBounds.getHeight());
        return serial;
    }

    return std::nullopt;
}

void XWindowSystem::startHostManagedResize (::Window windowH,
                                            ResizableBorderComponent::Zone zone)
{
    const auto moveResize = XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_WM_MOVERESIZE");

    if (moveResize == None)
        return;

    XWindowSystemUtilities::ScopedXLock xLock;

    ungrabPointer();

    const auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));
    const auto mouseDown = getCurrentMousePosition();

    XClientMessageEvent clientMsg;
    clientMsg.display = display;
    clientMsg.window = windowH;
    clientMsg.type = ClientMessage;
    clientMsg.format = 32;
    clientMsg.message_type = moveResize;
    clientMsg.data.l[0] = (long) mouseDown.x;
    clientMsg.data.l[1] = (long) mouseDown.y;
    clientMsg.data.l[2] = [&]
    {
        // It's unclear which header is supposed to contain these
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_TOPLEFT      = 0;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_TOP          = 1;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_TOPRIGHT     = 2;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_RIGHT        = 3;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT  = 4;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_BOTTOM       = 5;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_BOTTOMLEFT   = 6;
        static constexpr auto _NET_WM_MOVERESIZE_SIZE_LEFT         = 7;
        static constexpr auto _NET_WM_MOVERESIZE_MOVE              = 8;

        using F = ResizableBorderComponent::Zone::Zones;

        switch (zone.getZoneFlags())
        {
            case F::top | F::left:      return _NET_WM_MOVERESIZE_SIZE_TOPLEFT;
            case F::top:                return _NET_WM_MOVERESIZE_SIZE_TOP;
            case F::top | F::right:     return _NET_WM_MOVERESIZE_SIZE_TOPRIGHT;
            case F::right:              return _NET_WM_MOVERESIZE_SIZE_RIGHT;
            case F::bottom | F::right:  return _NET_WM_MOVERESIZE_SIZE_BOTTOMRIGHT;
            case F::bottom:             return _NET_WM_MOVERESIZE_SIZE_BOTTOM;
            case F::bottom | F::left:   return _NET_WM_MOVERESIZE_SIZE_BOTTOMLEFT;
            case F::left:               return _NET_WM_MOVERESIZE_SIZE_LEFT;
        }

        return _NET_WM_MOVERESIZE_MOVE;
    }();
    clientMsg.data.l[3] = 0;
    clientMsg.data.l[4] = 1;

    X11Symbols::getInstance()->xSendEvent (display,
                                           root,
                                           false,
                                           SubstructureRedirectMask | SubstructureNotifyMask,
                                           unalignedPointerCast<XEvent*> (&clientMsg));
}

bool XWindowSystem::grabPointerForExternalDrag (::Window windowH, Cursor cursor) const
{
    XWindowSystemUtilities::ScopedXLock xLock;

   #if JUCE_USE_XINPUT
    // The X server refuses a core grab while the pointer has an XInput grab, and a button press
    // delivered as an XInput event creates one.
    if (const auto pointer = XInputHelpers::getClientPointer (display))
    {
        unsigned char maskData[XIMaskLen (XI_LASTEVENT)] = {};
        XISetMask (maskData, XI_Motion);
        XISetMask (maskData, XI_ButtonRelease);

        XIEventMask eventMask;
        eventMask.deviceid = *pointer;
        eventMask.mask_len = sizeof (maskData);
        eventMask.mask = maskData;

        // All events go to the grabbing window, so that the drag also tracks the pointer and ends
        // correctly over this application's other windows.
        return X11Symbols::getInstance()->xiGrabDevice (display, *pointer, windowH, CurrentTime, cursor,
                                                        GrabModeAsync, GrabModeAsync, False, &eventMask) == GrabSuccess;
    }
   #endif

    const auto eventMask = (unsigned int) (Button1MotionMask | ButtonReleaseMask);

    if (X11Symbols::getInstance()->xGrabPointer (display, windowH, True, eventMask,
                                                 GrabModeAsync, GrabModeAsync, None, None, CurrentTime) != GrabSuccess)
        return false;

    // No other method of changing the pointer seems to work, this call is needed from this very context
    X11Symbols::getInstance()->xChangeActivePointerGrab (display, eventMask, cursor, CurrentTime);
    return true;
}

void XWindowSystem::ungrabPointer() const
{
    XWindowSystemUtilities::ScopedXLock xLock;

   #if JUCE_USE_XINPUT
    if (const auto pointer = XInputHelpers::getClientPointer (display))
    {
        X11Symbols::getInstance()->xiUngrabDevice (display, *pointer, CurrentTime);
        return;
    }
   #endif

    X11Symbols::getInstance()->xUngrabPointer (display, CurrentTime);
}

void XWindowSystem::updateSizeHints (::Window windowH, ComponentPeer& peer, Rectangle<int> physicalBounds) const
{
    XWindowSystemUtilities::ScopedXLock xLock;

    if (auto hints = makeXFreePtr (X11Symbols::getInstance()->xAllocSizeHints()))
    {
        hints->flags  = USSize | USPosition;
        hints->x      = physicalBounds.getX();
        hints->y      = physicalBounds.getY();
        hints->width  = physicalBounds.getWidth();
        hints->height = physicalBounds.getHeight();

        // A window in kiosk mode has to be able to cover the display
        const auto hasLimits = ! peer.isKioskMode();

        if (hasLimits && (peer.getStyleFlags() & ComponentPeer::windowIsResizable) == 0)
        {
            hints->min_width  = hints->max_width  = physicalBounds.getWidth();
            hints->min_height = hints->max_height = physicalBounds.getHeight();
            hints->flags |= PMinSize | PMaxSize;
        }
        else if (auto* c = peer.getConstrainer(); hasLimits && c != nullptr)
        {
            const auto windowBorder = [&]() -> BorderSize<int>
            {
                if (const auto& frameSize = peer.getFrameSizeIfPresent())
                    return *frameSize;

                return {};
            }();

            const auto factor       = peer.getPlatformScaleFactor();
            const auto leftAndRight = windowBorder.getLeftAndRight();
            const auto topAndBottom = windowBorder.getTopAndBottom();

            const auto scaledLimit = [factor] (int limit, int border)
            {
                const auto scaled = jmin ((double) std::numeric_limits<int>::max(), factor * limit);
                return jmax (1, (int) scaled - border);
            };

            // The window manager can't call the constrainer during a resize, so find the limits
            // by checking out-of-range sizes. This accounts for constrainers that wrap another
            // constrainer.
            const auto current = windowBorder.addedTo ((physicalBounds.toDouble() / factor).toNearestInt());
            const auto largeExtent = 0x00ffffff;
            const Rectangle<int> unlimited { -largeExtent, -largeExtent, 4 * largeExtent, 4 * largeExtent };

            const auto constrainedSize = [&] (int extent)
            {
                auto bounds = current.withSize (extent, extent);
                c->checkBounds (bounds, current, unlimited, false, false, true, true);
                return bounds;
            };

            const auto smallest = constrainedSize (0);
            const auto largest  = constrainedSize (largeExtent);

            hints->min_width  = scaledLimit (smallest.getWidth(),  leftAndRight);
            hints->max_width  = scaledLimit (largest.getWidth(),   leftAndRight);
            hints->min_height = scaledLimit (smallest.getHeight(), topAndBottom);
            hints->max_height = scaledLimit (largest.getHeight(),  topAndBottom);
            hints->flags |= PMinSize | PMaxSize;
        }

        X11Symbols::getInstance()->xSetWMNormalHints (display, windowH, hints.get());
    }
}

bool XWindowSystem::contains (::Window windowH, Point<int> localPos) const
{
    ::Window root, child;
    int wx, wy;
    unsigned int ww, wh, bw, bitDepth;

    XWindowSystemUtilities::ScopedXLock xLock;

    return X11Symbols::getInstance()->xGetGeometry (display, (::Drawable) windowH, &root, &wx, &wy, &ww, &wh, &bw, &bitDepth)
          && X11Symbols::getInstance()->xTranslateCoordinates (display, windowH, windowH, localPos.getX(), localPos.getY(), &wx, &wy, &child)
          && child == None;
}

ComponentPeer::OptionalBorderSize XWindowSystem::getBorderSize (::Window windowH) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::ScopedXLock xLock;
    auto hints = XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_FRAME_EXTENTS");

    if (hints != None)
    {
        XWindowSystemUtilities::GetXProperty prop (display, windowH, hints, 0, 4, false, XA_CARDINAL);

        if (prop.success && prop.actualFormat == 32)
        {
            auto data = prop.data;
            std::array<unsigned long, 4> sizes;

            for (auto& size : sizes)
            {
                memcpy (&size, data, sizeof (unsigned long));
                data += sizeof (unsigned long);
            }

            return ComponentPeer::OptionalBorderSize ({ (int) sizes[2], (int) sizes[0], (int) sizes[3], (int) sizes[1] });
        }
    }

    return {};
}

Rectangle<int> XWindowSystem::getWindowBounds (::Window windowH, ::Window parentWindow)
{
    jassert (windowH != 0);

    Window root, child;
    int wx = 0, wy = 0;
    unsigned int ww = 0, wh = 0, bw, bitDepth;

    XWindowSystemUtilities::ScopedXLock xLock;

    if (X11Symbols::getInstance()->xGetGeometry (display, (::Drawable) windowH, &root, &wx, &wy, &ww, &wh, &bw, &bitDepth))
    {
        int rootX = 0, rootY = 0;

        if (! X11Symbols::getInstance()->xTranslateCoordinates (display, windowH, root, 0, 0, &rootX, &rootY, &child))
            rootX = rootY = 0;

        if (parentWindow == 0)
        {
            wx = rootX;
            wy = rootY;
        }
        else
        {
            // XGetGeometry returns wx and wy relative to the parent window's origin.
            // XTranslateCoordinates returns rootX and rootY relative to the root window.
            parentScreenPosition = Point<int> (rootX - wx, rootY - wy);
        }
    }

    return { wx, wy, (int) ww, (int) wh };
}

Point<int> XWindowSystem::getPhysicalParentScreenPosition() const
{
    return parentScreenPosition;
}

Point<int> XWindowSystem::getScreenPosition (::Window windowH) const
{
    XWindowSystemUtilities::ScopedXLock xLock;

    const auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));
    int x = 0, y = 0;
    Window child;

    if (! X11Symbols::getInstance()->xTranslateCoordinates (display, windowH, root, 0, 0, &x, &y, &child))
        return {};

    return { x, y };
}

void XWindowSystem::setMinimised (::Window windowH, bool shouldBeMinimised) const
{
    jassert (windowH != 0);

    if (shouldBeMinimised)
    {
        auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));

        XClientMessageEvent clientMsg;
        clientMsg.display = display;
        clientMsg.window = windowH;
        clientMsg.type = ClientMessage;
        clientMsg.format = 32;
        clientMsg.message_type = atoms.changeState;
        clientMsg.data.l[0] = IconicState;

        XWindowSystemUtilities::ScopedXLock xLock;
        X11Symbols::getInstance()->xSendEvent (display, root, false, SubstructureRedirectMask | SubstructureNotifyMask, (XEvent*) &clientMsg);
    }
    else
    {
        // The window manager may ignore a request with the time of this window's last input if
        // another window has been used since.
        activateWindow (windowH, CurrentTime);
    }
}

bool XWindowSystem::isMinimised (::Window w) const
{
    return isHidden (w);
}

static void sendWindowStateRequest (::Display* display, ::Window windowH, bool shouldAdd, Atom firstState, Atom secondState = None)
{
    const auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));

    XEvent ev{};
    ev.xclient.type = ClientMessage;
    ev.xclient.window = windowH;
    ev.xclient.message_type = XWindowSystemUtilities::Atoms::getCreating (display, "_NET_WM_STATE");
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = shouldAdd;
    ev.xclient.data.l[1] = (long) firstState;
    ev.xclient.data.l[2] = (long) secondState;
    ev.xclient.data.l[3] = 1; // Normal source

    XWindowSystemUtilities::ScopedXLock xLock;
    X11Symbols::getInstance()->xSendEvent (display, root, false, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    X11Symbols::getInstance()->xFlush (display);
}

void XWindowSystem::setMaximised (::Window windowH, bool shouldBeMaximised) const
{
    sendWindowStateRequest (display,
                            windowH,
                            shouldBeMaximised,
                            XWindowSystemUtilities::Atoms::getCreating (display, "_NET_WM_STATE_MAXIMIZED_HORZ"),
                            XWindowSystemUtilities::Atoms::getCreating (display, "_NET_WM_STATE_MAXIMIZED_VERT"));
}

void XWindowSystem::setFullScreenState (ComponentPeer& peer, bool shouldBeFullScreen) const
{
    const auto windowH = (::Window) peer.getNativeHandle();

    // The window manager may refuse the request if the size of the window is limited
    if (shouldBeFullScreen)
        updateSizeHints (windowH, peer, (peer.getBounds().toDouble() * peer.getPlatformScaleFactor()).toNearestInt());

    // The window manager may have set this state itself, for a window that covers a display
    if (const auto fullScreen = XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_WM_STATE_FULLSCREEN"); fullScreen != None)
        sendWindowStateRequest (display, windowH, shouldBeFullScreen, fullScreen);
}

void XWindowSystem::toFront (::Window windowH, bool) const
{
    activateWindow (windowH, (::Time) getUserTime (windowH));
}

void XWindowSystem::activateWindow (::Window windowH, ::Time time) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::ScopedXLock xLock;
    XEvent ev;
    ev.xclient.type = ClientMessage;
    ev.xclient.serial = 0;
    ev.xclient.send_event = True;
    ev.xclient.message_type = atoms.activeWin;
    ev.xclient.window = windowH;
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = 2;
    ev.xclient.data.l[1] = (long) time;
    ev.xclient.data.l[2] = 0;
    ev.xclient.data.l[3] = 0;
    ev.xclient.data.l[4] = 0;

    X11Symbols::getInstance()->xSendEvent (display, X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display)),
                                           False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);

    X11Symbols::getInstance()->xSync (display, False);
}

void XWindowSystem::toBehind (::Window windowH, ::Window otherWindow) const
{
    jassert (windowH != 0 && otherWindow != 0);

    Window newStack[] = { findTopLevelWindowOf (otherWindow),
                          findTopLevelWindowOf (windowH) };

    XWindowSystemUtilities::ScopedXLock xLock;
    X11Symbols::getInstance()->xRestackWindows (display, newStack, numElementsInArray (newStack));
}

bool XWindowSystem::isFocused (::Window windowH) const
{
    jassert (windowH != 0);

    int revert = 0;
    Window focusedWindow = 0;
    XWindowSystemUtilities::ScopedXLock xLock;
    X11Symbols::getInstance()->xGetInputFocus (display, &focusedWindow, &revert);

    if (focusedWindow == PointerRoot)
        return false;

    return isParentWindowOf (windowH, focusedWindow);
}

// Processes are compared through _NET_WM_PID, which most toolkits set. Without it, only the
// top-level window that contains windowH counts.
bool XWindowSystem::isWindowOfFocusedClient (::Window windowH) const
{
    jassert (windowH != 0);

    int revert = 0;
    Window focusedWindow = 0;
    XWindowSystemUtilities::ScopedXLock xLock;
    X11Symbols::getInstance()->xGetInputFocus (display, &focusedWindow, &revert);

    if (focusedWindow == None || focusedWindow == PointerRoot)
        return false;

    const auto topLevel = findTopLevelClientWindowOf (windowH);
    const auto focusedTopLevel = findTopLevelClientWindowOf (focusedWindow);

    if (topLevel == focusedTopLevel)
        return true;

    const auto getPid = [this] (::Window w) -> std::optional<unsigned long>
    {
        XWindowSystemUtilities::GetXProperty prop (display, w, atoms.pid, 0, 1, false, XA_CARDINAL);

        if (! prop.success || prop.actualFormat != 32 || prop.numItems != 1 || prop.data == nullptr)
            return {};

        unsigned long pid = 0;
        memcpy (&pid, prop.data, sizeof (unsigned long));
        return pid;
    };

    const auto pid = getPid (topLevel);
    return pid.has_value() && pid == getPid (focusedTopLevel);
}

::Window XWindowSystem::getFocusWindow (::Window windowH) const
{
    jassert (windowH != 0);

   #if JUCE_X11_SUPPORTS_XEMBED
    if (auto w = (::Window) juce_getCurrentFocusWindow (dynamic_cast<X11ComponentPeer*> (getPeerFor (windowH))))
        return w;
   #endif

    return windowH;
}

bool XWindowSystem::grabFocus (::Window windowH) const
{
    jassert (windowH != 0);

    XWindowAttributes atts;
    XWindowSystemUtilities::ScopedXLock xLock;

    if (windowH != 0
        && X11Symbols::getInstance()->xGetWindowAttributes (display, windowH, &atts)
        && atts.map_state == IsViewable
        && ! isFocused (windowH))
    {
        X11Symbols::getInstance()->xSetInputFocus (display, getFocusWindow (windowH), RevertToParent, (::Time) getUserTime (windowH));
        return true;
    }

    return false;
}

bool XWindowSystem::canUseSemiTransparentWindows() const
{
   #if JUCE_USE_XRENDER
    if (XRender::hasCompositingWindowManager (display))
    {
        int matchedDepth = 0, desiredDepth = 32;

        return Visuals::findVisualFormat (display, desiredDepth, matchedDepth) != nullptr
                && matchedDepth == desiredDepth;
    }
   #endif

    return false;
}

bool XWindowSystem::canUseARGBImages() const
{
    static bool canUseARGB = false;

   #if JUCE_USE_XSHM
    static bool checked = false;

    if (! checked)
    {
        if (XSHMHelpers::isShmAvailable (display))
        {
            XWindowSystemUtilities::ScopedXLock xLock;
            XShmSegmentInfo segmentinfo;

            auto testImage = X11Symbols::getInstance()->xShmCreateImage (display,
                                                                         X11Symbols::getInstance()->xDefaultVisual (display, X11Symbols::getInstance()->xDefaultScreen (display)),
                                                                         24, ZPixmap, nullptr, &segmentinfo, 64, 64);

            canUseARGB = testImage != nullptr && testImage->bits_per_pixel == 32;
            X11Symbols::getInstance()->xDestroyImage (testImage);
        }
        else
        {
            canUseARGB = false;
        }

        checked = true;
    }
   #endif

    return canUseARGB;
}

bool XWindowSystem::canUseMultiTouch() const
{
   #if JUCE_USE_XINPUT
    return XInputHelpers::setupXI2 (display).has_value();
   #endif

    return false;
}

bool XWindowSystem::isDarkModeActive() const
{
    const auto themeName = [this]() -> String
    {
        if (xSettings != nullptr)
        {
            const auto themeNameSetting = xSettings->getSetting (getThemeNameSettingName());

            if (themeNameSetting.isValid()
                && themeNameSetting.stringValue.isNotEmpty())
            {
                return themeNameSetting.stringValue;
            }
        }

        ChildProcess gsettings;

        if (File ("/usr/bin/gsettings").existsAsFile()
            && gsettings.start ("/usr/bin/gsettings get org.gnome.desktop.interface gtk-theme", ChildProcess::wantStdOut))
        {
            if (gsettings.waitForProcessToFinish (200))
                return gsettings.readAllProcessOutput();
        }

        return {};
    }();

    return (themeName.isNotEmpty()
          && (themeName.containsIgnoreCase ("dark") || themeName.containsIgnoreCase ("black")));
}

Image XWindowSystem::createImage (bool isSemiTransparent, int width, int height, bool argb) const
{
    auto visualAndDepth = displayVisuals->getBestVisualForWindow (isSemiTransparent);

   #if JUCE_USE_XSHM
    return Image (new XBitmapImage (argb ? Image::ARGB : Image::RGB,
   #else
    return Image (new XBitmapImage (Image::RGB,
   #endif
                                    (width + 31) & ~31,
                                    (height + 31) & ~31,
                                    false, (unsigned int) visualAndDepth.depth, visualAndDepth.visual));
}

void XWindowSystem::blitToWindow (::Window windowH, Image image, Rectangle<int> destinationRect, Rectangle<int> totalRect) const
{
    jassert (windowH != 0);

    auto* xbitmap = static_cast<XBitmapImage*> (image.getPixelData().get());

    xbitmap->blitToWindow (windowH,
                           destinationRect.getX(), destinationRect.getY(),
                           (unsigned int) destinationRect.getWidth(),
                           (unsigned int) destinationRect.getHeight(),
                           destinationRect.getX() - totalRect.getX(), destinationRect.getY() - totalRect.getY());
}

void XWindowSystem::processPendingPaintsForWindow (::Window windowH)
{
   #if JUCE_USE_XSHM
    if (! XSHMHelpers::isShmAvailable (display))
        return;

    if (getNumPaintsPendingForWindow (windowH) > 0)
    {
        XWindowSystemUtilities::ScopedXLock xLock;

        XEvent evt;
        while (X11Symbols::getInstance()->xCheckTypedWindowEvent (display, windowH, shmCompletionEvent, &evt))
            removePendingPaintForWindow (windowH);
    }
   #endif
}

int XWindowSystem::getNumPaintsPendingForWindow (::Window windowH)
{
   #if JUCE_USE_XSHM
    if (XSHMHelpers::isShmAvailable (display))
        return shmPaintsPendingMap[windowH];
   #endif

    return 0;
}

void XWindowSystem::addPendingPaintForWindow (::Window windowH)
{
   #if JUCE_USE_XSHM
    if (XSHMHelpers::isShmAvailable (display))
        ++shmPaintsPendingMap[windowH];
   #endif
}

void XWindowSystem::removePendingPaintForWindow (::Window windowH)
{
   #if JUCE_USE_XSHM
    if (XSHMHelpers::isShmAvailable (display))
        --shmPaintsPendingMap[windowH];
   #endif
}

void XWindowSystem::setScreenSaverEnabled (bool enabled) const
{
    using tXScreenSaverSuspend = void (*) (Display*, Bool);
    static tXScreenSaverSuspend xScreenSaverSuspend = nullptr;

    if (xScreenSaverSuspend == nullptr)
        if (void* h = dlopen ("libXss.so.1", RTLD_GLOBAL | RTLD_NOW))
            xScreenSaverSuspend = (tXScreenSaverSuspend) dlsym (h, "XScreenSaverSuspend");

    XWindowSystemUtilities::ScopedXLock xLock;

    NullCheckedInvocation::invoke (xScreenSaverSuspend, display, ! enabled);
}

Point<int> XWindowSystem::queryPointerPosition() const
{
    Window root, child;
    int x, y, winx, winy;
    unsigned int mask;

    XWindowSystemUtilities::ScopedXLock xLock;

    if (X11Symbols::getInstance()->xQueryPointer (display,
                                                  X11Symbols::getInstance()->xRootWindow (display,
                                                                                          X11Symbols::getInstance()->xDefaultScreen (display)),
                                                  &root, &child,
                                                  &x, &y, &winx, &winy, &mask) == False)
    {
        x = y = -1;
    }

    return { x, y };
}

Point<float> XWindowSystem::getCurrentMousePosition() const
{
    const auto reportedPosition = queryPointerPosition();

    if (lastForwardedClick.has_value() && lastForwardedClick->isCurrent (reportedPosition))
        return lastForwardedClick->screenPosition.toFloat();

    return reportedPosition.toFloat();
}

void XWindowSystem::clickForwarded (const XButtonEvent& buttonEvent)
{
    lastForwardedClick = ForwardedClick { { buttonEvent.x_root, buttonEvent.y_root }, queryPointerPosition() };
}

void XWindowSystem::pointerSeenByServer()
{
    lastForwardedClick.reset();
}

void XWindowSystem::setMousePosition (Point<float> pos) const
{
    XWindowSystemUtilities::ScopedXLock xLock;

    auto root = X11Symbols::getInstance()->xRootWindow (display,
                                                        X11Symbols::getInstance()->xDefaultScreen (display));

    X11Symbols::getInstance()->xWarpPointer (display, None, root, 0, 0, 0, 0,
                                             roundToInt (pos.getX()), roundToInt (pos.getY()));
}

Cursor XWindowSystem::createCustomMouseCursorInfo (const Image& image, Point<int> hotspot) const
{
    if (display == nullptr)
        return {};

    XWindowSystemUtilities::ScopedXLock xLock;

    auto imageW = (unsigned int) image.getWidth();
    auto imageH = (unsigned int) image.getHeight();
    auto hotspotX = hotspot.x;
    auto hotspotY = hotspot.y;

   #if JUCE_USE_XCURSOR
    if (auto xcImage = makeDeletedPtr (X11Symbols::getInstance()->xcursorImageCreate ((int) imageW, (int) imageH),
                                       [] (XcursorImage* i) { X11Symbols::getInstance()->xcursorImageDestroy (i); }))
    {
        xcImage->xhot = (XcursorDim) hotspotX;
        xcImage->yhot = (XcursorDim) hotspotY;
        auto* dest = xcImage->pixels;

        for (int y = 0; y < (int) imageH; ++y)
            for (int x = 0; x < (int) imageW; ++x)
                *dest++ = image.getPixelAt (x, y).getARGB();

        auto result = X11Symbols::getInstance()->xcursorImageLoadCursor (display, xcImage.get());

        if (result != Cursor{})
            return result;
    }
   #endif

    auto root = X11Symbols::getInstance()->xRootWindow (display,
                                                        X11Symbols::getInstance()->xDefaultScreen (display));

    unsigned int cursorW, cursorH;
    if (! X11Symbols::getInstance()->xQueryBestCursor (display, root, imageW, imageH, &cursorW, &cursorH))
        return {};

    Image im (Image::ARGB, (int) cursorW, (int) cursorH, true);

    {
        Graphics g (im);

        if (imageW > cursorW || imageH > cursorH)
        {
            hotspotX = (hotspotX * (int) cursorW) / (int) imageW;
            hotspotY = (hotspotY * (int) cursorH) / (int) imageH;

            g.drawImage (image, Rectangle<float> ((float) imageW, (float) imageH),
                         RectanglePlacement::xLeft | RectanglePlacement::yTop | RectanglePlacement::onlyReduceInSize);
        }
        else
        {
            g.drawImageAt (image, 0, 0);
        }
    }

    auto stride = (cursorW + 7) >> 3;
    HeapBlock<char> maskPlane, sourcePlane;
    maskPlane.calloc (stride * cursorH);
    sourcePlane.calloc (stride * cursorH);

    auto msbfirst = (X11Symbols::getInstance()->xBitmapBitOrder (display) == MSBFirst);

    for (auto y = (int) cursorH; --y >= 0;)
    {
        for (auto x = (int) cursorW; --x >= 0;)
        {
            auto mask   = (char) (1 << (msbfirst ? (7 - (x & 7)) : (x & 7)));
            auto offset = (unsigned int) y * stride + ((unsigned int) x >> 3);

            auto c = im.getPixelAt (x, y);

            if (c.getAlpha() >= 128)        maskPlane[offset]   |= mask;
            if (c.getBrightness() >= 0.5f)  sourcePlane[offset] |= mask;
        }
    }

    auto xFreePixmap = [this] (Pixmap& p) { X11Symbols::getInstance()->xFreePixmap (display, p); };
    XValueHolder<Pixmap> sourcePixmap (X11Symbols::getInstance()->xCreatePixmapFromBitmapData (display, root, sourcePlane.getData(), cursorW, cursorH, 0xffff, 0, 1), xFreePixmap);
    XValueHolder<Pixmap> maskPixmap   (X11Symbols::getInstance()->xCreatePixmapFromBitmapData (display, root, maskPlane.getData(),   cursorW, cursorH, 0xffff, 0, 1), xFreePixmap);

    XColor white, black;
    black.red = black.green = black.blue = 0;
    white.red = white.green = white.blue = 0xffff;

    return X11Symbols::getInstance()->xCreatePixmapCursor (display, sourcePixmap.value, maskPixmap.value, &white, &black,
                                                           (unsigned int) hotspotX, (unsigned int) hotspotY);
}

void XWindowSystem::deleteMouseCursor (Cursor cursorHandle) const
{
    if (cursorHandle != Cursor{} && display != nullptr)
    {
        XWindowSystemUtilities::ScopedXLock xLock;
        X11Symbols::getInstance()->xFreeCursor (display, (Cursor) cursorHandle);
    }
}

static Cursor createDraggingHandCursor()
{
    constexpr unsigned char dragHandData[] = {
        71,73,70,56,57,97,16,0,16,0,145,2,0,0,0,0,255,255,255,0,0,0,0,0,0,33,249,4,1,0,0,2,0,44,0,0,0,0,16,0,16,0,
        0,2,52,148,47,0,200,185,16,130,90,12,74,139,107,84,123,39,132,117,151,116,132,146,248,60,209,138,98,22,203,
        114,34,236,37,52,77,217, 247,154,191,119,110,240,193,128,193,95,163,56,60,234,98,135,2,0,59
    };

    auto image = ImageFileFormat::loadFrom (dragHandData, (size_t) numElementsInArray (dragHandData));
    return XWindowSystem::getInstance()->createCustomMouseCursorInfo (std::move (image), { 8, 7 });
}

Cursor XWindowSystem::createStandardMouseCursor (MouseCursor::StandardCursorType type) const
{
    if (display == nullptr)
        return None;

    unsigned int shape;

    switch (type)
    {
        case MouseCursor::NormalCursor:
        case MouseCursor::ParentCursor:                  return None; // Use parent cursor
        case MouseCursor::NoCursor:                      return XWindowSystem::createCustomMouseCursorInfo (Image (Image::ARGB, 16, 16, true), {});

        case MouseCursor::WaitCursor:                    shape = XC_watch; break;
        case MouseCursor::IBeamCursor:                   shape = XC_xterm; break;
        case MouseCursor::PointingHandCursor:            shape = XC_hand2; break;
        case MouseCursor::LeftRightResizeCursor:         shape = XC_sb_h_double_arrow; break;
        case MouseCursor::UpDownResizeCursor:            shape = XC_sb_v_double_arrow; break;
        case MouseCursor::UpDownLeftRightResizeCursor:   shape = XC_fleur; break;
        case MouseCursor::TopEdgeResizeCursor:           shape = XC_top_side; break;
        case MouseCursor::BottomEdgeResizeCursor:        shape = XC_bottom_side; break;
        case MouseCursor::LeftEdgeResizeCursor:          shape = XC_left_side; break;
        case MouseCursor::RightEdgeResizeCursor:         shape = XC_right_side; break;
        case MouseCursor::TopLeftCornerResizeCursor:     shape = XC_top_left_corner; break;
        case MouseCursor::TopRightCornerResizeCursor:    shape = XC_top_right_corner; break;
        case MouseCursor::BottomLeftCornerResizeCursor:  shape = XC_bottom_left_corner; break;
        case MouseCursor::BottomRightCornerResizeCursor: shape = XC_bottom_right_corner; break;
        case MouseCursor::CrosshairCursor:               shape = XC_crosshair; break;
        case MouseCursor::DraggingHandCursor:            return createDraggingHandCursor();

        case MouseCursor::CopyingCursor:
        {
            constexpr unsigned char copyCursorData[] = {
                71,73,70,56,57,97,21,0,21,0,145,0,0,0,0,0,255,255,255,0,128,128,255,255,255,33,249,4,1,0,0,3,0,44,0,0,0,0,
                21,0,21,0,0,2,72,4,134,169,171,16,199,98,11,79,90,71,161,93,56,111,78,133,218,215,137,31,82,154,100,200,
                86,91,202,142,12,108,212,87,235,174,15,54,214,126,237,226,37,96,59,141,16,37,18,201,142,157,230,204,51,112,
                252,114,147,74,83,5,50,68,147,208,217,16,71,149,252,124,5,0,59,0,0
            };

            auto image = ImageFileFormat::loadFrom (copyCursorData, (size_t) numElementsInArray (copyCursorData));
            return createCustomMouseCursorInfo (std::move (image), { 1, 3 });
        }

        case MouseCursor::NumStandardCursorTypes:
        default:
        {
            jassertfalse;
            return None;
        }
    }

    XWindowSystemUtilities::ScopedXLock xLock;

    return X11Symbols::getInstance()->xCreateFontCursor (display, shape);
}

void XWindowSystem::showCursor (::Window windowH, Cursor cursorHandle) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::ScopedXLock xLock;
    X11Symbols::getInstance()->xDefineCursor (display, windowH, (Cursor) cursorHandle);
}

bool XWindowSystem::isKeyCurrentlyDown (int keyCode) const
{
    const auto keysym = KeySymTranslation::keySymForKeyPressCode (keyCode);

    XWindowSystemUtilities::ScopedXLock xLock;

    auto keycode = X11Symbols::getInstance()->xKeysymToKeycode (display, (KeySym) keysym);
    auto keybyte = keycode >> 3;
    auto keybit = (1 << (keycode & 7));

    return (Keys::keyStates [keybyte] & keybit) != 0;
}

ModifierKeys XWindowSystem::getNativeRealtimeModifiers() const
{
    ::Window root, child;
    int x, y, winx, winy;
    unsigned int mask;
    int mouseMods = 0, keyboardMods = 0, keyboardClearMods = 0;

    XWindowSystemUtilities::ScopedXLock xLock;

    // xQueryPointer doesn't emit masks for back/forward buttons
    if (X11Symbols::getInstance()->xQueryPointer (display,
                                                  X11Symbols::getInstance()->xRootWindow (display,
                                                                                          X11Symbols::getInstance()->xDefaultScreen (display)),
                                                  &root, &child, &x, &y, &winx, &winy, &mask) != False)
    {
        if ((mask & Button1Mask) != 0)  mouseMods |= ModifierKeys::leftButtonModifier;
        if ((mask & Button2Mask) != 0)  mouseMods |= ModifierKeys::middleButtonModifier;
        if ((mask & Button3Mask) != 0)  mouseMods |= ModifierKeys::rightButtonModifier;

        ((mask & ShiftMask)     != 0 ? keyboardMods : keyboardClearMods) |= ModifierKeys::shiftModifier;
        ((mask & ControlMask)   != 0 ? keyboardMods : keyboardClearMods) |= ModifierKeys::ctrlModifier;
    }

    // The X server only sees the buttons and keys of the devices its windows hold. A Wayland window
    // in this process may hold the other device, and its state must survive this query.
    const auto& inputState = LinuxInputState::get();
    auto mods = ModifierKeys::getCurrentModifiers();

    if (inputState.mayUpdatePointerState (LinuxInputBackend::x11))
        mods = mods.withoutMouseButtons().withFlags (mouseMods);

    if (inputState.mayUpdateKeyboardState (LinuxInputBackend::x11))
        mods = mods.withoutFlags (keyboardClearMods).withFlags (keyboardMods);

    ModifierKeys::currentModifiers = mods;

    // We are keeping track of the state of modifier keys and mouse buttons with the assumption that
    // for every mouse down we are going to receive a mouse up etc.
    //
    // This assumption is broken when getNativeRealtimeModifiers() is called. If for example we call
    // this function when the mouse cursor is in another application and the mouse button happens to
    // be down, then its represented state in currentModifiers may remain down indefinitely, since
    // we aren't going to receive an event when it's released.
    //
    // We mark this state in this variable, and we can restore synchronization when our window
    // receives an event again.
    Keys::modifierKeysAreStale = true;

    return ModifierKeys::getCurrentModifiers();
}

static std::vector<long> getCardinals (::Display* display, ::Window window, Atom atom)
{
    const XWindowSystemUtilities::GetXProperty prop (display, window, atom, 0, 1024, false, XA_CARDINAL);

    if (! prop.success || prop.actualType != XA_CARDINAL || prop.actualFormat != 32)
        return {};

    const auto* data = unalignedPointerCast<const long*> (prop.data);
    return { data, data + prop.numItems };
}

static std::vector<Rectangle<int>> getWorkAreas (::Display* display, ::Window root, Atom atom)
{
    const auto values = getCardinals (display, root, atom);
    std::vector<Rectangle<int>> result;

    for (size_t i = 0; i + 4 <= values.size(); i += 4)
        result.emplace_back ((int) values[i], (int) values[i + 1], (int) values[i + 2], (int) values[i + 3]);

    return result;
}

static std::vector<Rectangle<int>> getWorkAreasForCurrentDesktop (::Display* display, int numDisplays)
{
    using Atoms = XWindowSystemUtilities::Atoms;

    const auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));
    const auto desktopValues = getCardinals (display, root, Atoms::getIfExists (display, "_NET_CURRENT_DESKTOP"));
    const auto desktop = desktopValues.empty() ? 0 : (size_t) desktopValues.front();

    // GNOME reports an area for each display
    const auto gtkWorkAreas = "_GTK_WORKAREAS_D" + String (desktop);

    if (auto areas = getWorkAreas (display, root, Atoms::getIfExists (display, gtkWorkAreas.toRawUTF8())); ! areas.empty())
        return areas;

    // _NET_WORKAREA has one area for each desktop, which can't be divided between several displays
    if (numDisplays != 1)
        return {};

    const auto areas = getWorkAreas (display, root, Atoms::getIfExists (display, "_NET_WORKAREA"));

    if (areas.size() <= desktop)
        return {};

    return { areas[desktop] };
}

bool XWindowSystem::updateWorkAreas (Atom changedProperty)
{
    if (changedProperty != atoms.workArea && changedProperty != atoms.currentDesktop)
        return false;

    auto* desktop = Desktop::getInstanceWithoutCreating();

    if (desktop == nullptr)
        return false;

    const auto numDisplays = desktop->getDisplays().displays.size();
    const auto oldAreas = std::exchange (currentWorkAreas, getWorkAreasForCurrentDesktop (display, numDisplays));

    // Finding the displays can be slow, so switching between desktops with the same areas is ignored
    return changedProperty == atoms.workArea || oldAreas != currentWorkAreas;
}

Array<Displays::Display> XWindowSystem::findDisplays (float masterScale) const
{
    Array<Displays::Display> displays;
    auto workAreaHints = XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_WORKAREA");

   #if JUCE_USE_XRANDR
    {
        int major_opcode, first_event, first_error;

        if (X11Symbols::getInstance()->xQueryExtension (display, "RANDR", &major_opcode, &first_event, &first_error))
        {
            auto numMonitors = X11Symbols::getInstance()->xScreenCount (display);
            auto mainDisplay = X11Symbols::getInstance()->xRRGetOutputPrimary (display, X11Symbols::getInstance()->xRootWindow (display, 0));

            for (int i = 0; i < numMonitors; ++i)
            {
                auto rootWindow = X11Symbols::getInstance()->xRootWindow (display, i);

                if (workAreaHints != None && getWorkAreas (display, rootWindow, workAreaHints).empty())
                    continue;

                if (auto screens = makeDeletedPtr (X11Symbols::getInstance()->xRRGetScreenResources (display, rootWindow),
                                                   [] (XRRScreenResources* srs) { X11Symbols::getInstance()->xRRFreeScreenResources (srs); }))
                {
                    for (int j = 0; j < screens->noutput; ++j)
                    {
                        if (screens->outputs[j])
                        {
                            // Xrandr on the raspberry pi fails to determine the main display (mainDisplay == 0)!
                            // Detect this edge case and make the first found display the main display
                            if (! mainDisplay)
                                mainDisplay = screens->outputs[j];

                            if (auto output = makeDeletedPtr (X11Symbols::getInstance()->xRRGetOutputInfo (display, screens.get(), screens->outputs[j]),
                                                              [] (XRROutputInfo* oi) { X11Symbols::getInstance()->xRRFreeOutputInfo (oi); }))
                            {
                                if (output->crtc)
                                {
                                    if (auto crtc = makeDeletedPtr (X11Symbols::getInstance()->xRRGetCrtcInfo (display, screens.get(), output->crtc),
                                                                    [] (XRRCrtcInfo* ci) { X11Symbols::getInstance()->xRRFreeCrtcInfo (ci); }))
                                    {
                                        Displays::Display d;
                                        d.physicalBounds = { crtc->x, crtc->y, (int) crtc->width, (int) crtc->height };
                                        d.logicalBounds = d.physicalBounds.toFloat();
                                        d.isMain = (mainDisplay == screens->outputs[j]) && (i == 0);
                                        d.dpi = DisplayHelpers::getDisplayDPI (display, 0);

                                        d.verticalFrequencyHz = std::invoke ([&]() -> std::optional<double>
                                        {
                                            if (crtc->mode != None)
                                            {
                                                if (auto it = std::find_if (screens->modes,
                                                                            screens->modes + screens->nmode,
                                                                            [&crtc] (const auto& m) { return m.id == crtc->mode; });
                                                    it != screens->modes + screens->nmode)
                                                {
                                                    if (it->hTotal > 0 && it->vTotal > 0)
                                                        return (double) it->dotClock / ((double) it->hTotal * (double) it->vTotal);
                                                }
                                            }

                                            return {};
                                        });

                                        // The raspberry pi returns a zero sized display, so we need to guard for divide-by-zero
                                        if (output->mm_width > 0 && output->mm_height > 0)
                                            d.dpi = ((static_cast<double> (crtc->width)  * 25.4 * 0.5) / static_cast<double> (output->mm_width))
                                                  + ((static_cast<double> (crtc->height) * 25.4 * 0.5) / static_cast<double> (output->mm_height));

                                        auto scale = DisplayHelpers::getDisplayScale (output->name, d.dpi);
                                        scale = scale <= 0.1 ? 1.0 : scale;

                                        d.scale = masterScale * scale;

                                        if (d.isMain)
                                            displays.insert (0, d);
                                        else
                                            displays.add (d);
                                    }
                                }
                            }
                        }
                    }
                }
            }

            if (! displays.isEmpty() && ! displays.getReference (0).isMain)
                displays.getReference (0).isMain = true;
        }
    }

    if (displays.isEmpty())
   #endif
   #if JUCE_USE_XINERAMA
    {
        auto screens = DisplayHelpers::xineramaQueryDisplays (display);
        auto numMonitors = screens.size();

        for (int index = 0; index < numMonitors; ++index)
        {
            for (auto j = numMonitors; --j >= 0;)
            {
                if (screens[j].screen_number == index)
                {
                    Displays::Display d;
                    d.physicalBounds = { screens[j].x_org, screens[j].y_org, screens[j].width, screens[j].height };
                    d.logicalBounds = d.physicalBounds.toFloat();
                    d.isMain = (index == 0);
                    d.scale = masterScale;
                    d.dpi = DisplayHelpers::getDisplayDPI (display, 0); // (all screens share the same DPI)

                    displays.add (d);
                }
            }
        }
    }

    if (displays.isEmpty())
   #endif
    {
        if (workAreaHints != None)
        {
            auto numMonitors = X11Symbols::getInstance()->xScreenCount (display);

            for (int i = 0; i < numMonitors; ++i)
            {
                const auto workAreas = getWorkAreas (display, X11Symbols::getInstance()->xRootWindow (display, i), workAreaHints);

                if (! workAreas.empty() && ! workAreas.front().isEmpty())
                {
                    Displays::Display d;

                    d.physicalBounds = workAreas.front();
                    d.logicalBounds = d.physicalBounds.toFloat();
                    d.isMain = displays.isEmpty();
                    d.scale = masterScale;
                    d.dpi = DisplayHelpers::getDisplayDPI (display, i);

                    displays.add (d);
                }
            }
        }

        if (displays.isEmpty())
        {
            Displays::Display d;
            d.physicalBounds = { X11Symbols::getInstance()->xDisplayWidth  (display, X11Symbols::getInstance()->xDefaultScreen (display)),
                                 X11Symbols::getInstance()->xDisplayHeight (display, X11Symbols::getInstance()->xDefaultScreen (display)) };
            d.logicalBounds = d.physicalBounds.toFloat();
            d.isMain = true;
            d.scale = masterScale;
            d.dpi = DisplayHelpers::getDisplayDPI (display, 0);

            displays.add (d);
        }
    }

    const auto workAreas = getWorkAreasForCurrentDesktop (display, displays.size());

    for (auto& d : displays)
    {
        const auto workArea = std::find_if (workAreas.begin(), workAreas.end(), [&d] (const auto& area)
        {
            return area.intersects (d.physicalBounds);
        });

        d.userBounds = (workArea != workAreas.end() ? workArea->getIntersection (d.physicalBounds)
                                                    : d.physicalBounds).toFloat();
    }

    return displays;
}

// Xwayland's screen runs from the origin to the far edge of the compositor's layout, in the
// pixels that X11 clients are expected to draw. Compositors express scales in 120ths, and
// report logical sizes as whole numbers.
static std::optional<double> calculateXwaylandScale (const Array<Displays::Display>& waylandDisplays, float masterScale, int screenWidth)
{
    auto layoutRight = 0.0f;

    for (const auto& d : waylandDisplays)
        layoutRight = jmax (layoutRight, d.logicalBounds.getRight());

    const auto compositorLayoutRight = (double) layoutRight * masterScale;

    if (screenWidth <= 0 || compositorLayoutRight <= 0.0)
        return {};

    return jmax (1.0, std::round (120.0 * screenWidth / compositorLayoutRight) / 120.0);
}

std::optional<double> XWindowSystem::getXwaylandScale() const
{
    if (! isUsingWaylandBackend())
        return {};

    // While the compositor has no output there is no layout to compare the screen with
    if (! WaylandWindowSystem::getInstance()->hasUsableOutput())
        return {};

    const auto& desktop = Desktop::getInstance();
    return calculateXwaylandScale (desktop.getDisplays().displays, desktop.getGlobalScaleFactor(), screenWidth);
}

std::optional<double> XWindowSystem::getXwaylandDisplayScale() const
{
    if (const auto scale = getXwaylandScale())
        return *scale * Desktop::getInstance().getGlobalScaleFactor();

    return {};
}

Point<float> XWindowSystem::logicalToPhysical (Point<float> logical) const
{
    if (const auto scale = getXwaylandDisplayScale())
        return logical * (float) *scale;

    return Desktop::getInstance().getDisplays().logicalToPhysical (logical);
}

Point<float> XWindowSystem::physicalToLogical (Point<float> physical) const
{
    if (const auto scale = getXwaylandDisplayScale())
        return physical / (float) *scale;

    return Desktop::getInstance().getDisplays().physicalToLogical (physical);
}

const Displays::Display* XWindowSystem::getDisplayForPhysicalBounds (Rectangle<int> physicalBounds) const
{
    const auto& displays = Desktop::getInstance().getDisplays();

    if (const auto scale = getXwaylandDisplayScale())
        return displays.getDisplayForRect ((physicalBounds.toFloat() / (float) *scale).toNearestInt());

    return displays.getDisplayForRect (physicalBounds, true);
}

::Window XWindowSystem::createKeyProxy (::Window windowH)
{
    jassert (windowH != 0);

    XSetWindowAttributes swa;
    swa.event_mask = KeyPressMask | KeyReleaseMask | FocusChangeMask;

    auto keyProxy = X11Symbols::getInstance()->xCreateWindow (display, windowH,
                                                              -1, -1, 1, 1, 0, 0,
                                                              InputOnly, CopyFromParent,
                                                              CWEventMask,
                                                              &swa);

    X11Symbols::getInstance()->xMapWindow (display, keyProxy);

    return keyProxy;
}

void XWindowSystem::deleteKeyProxy (::Window keyProxy) const
{
    jassert (keyProxy != 0);

    X11Symbols::getInstance()->xDestroyWindow (display, keyProxy);
    X11Symbols::getInstance()->xSync (display, false);

    XEvent event;
    while (X11Symbols::getInstance()->xCheckWindowEvent (display, keyProxy, getAllEventsMask (false), &event) == True)
    {}
}

bool XWindowSystem::externalDragFileInit (ComponentPeer* sourcePeer, const StringArray& files, bool, std::function<void()>&& callback) const
{
    auto* peer = dynamic_cast<X11ComponentPeer*> (sourcePeer);

    if (peer == nullptr)
        return false;

    auto& dragState = dragAndDropStateMap[peer];

    if (dragState.isDragging())
        return false;

    StringArray uriList;

    for (auto& f : files)
    {
        if (f.matchesWildcard ("?*://*", false))
            uriList.add (f);
        else
            uriList.add ("file://" + f);
    }

    return dragState.externalDragInit ((::Window) peer->getNativeHandle(), false, uriList.joinIntoString ("\r\n"), std::move (callback));
}

bool XWindowSystem::externalDragTextInit (ComponentPeer* sourcePeer, const String& text, std::function<void()>&& callback) const
{
    auto* peer = dynamic_cast<X11ComponentPeer*> (sourcePeer);

    if (peer == nullptr)
        return false;

    auto& dragState = dragAndDropStateMap[peer];

    if (dragState.isDragging())
        return false;

    return dragState.externalDragInit ((::Window) peer->getNativeHandle(), true, text, std::move (callback));
}

void XWindowSystem::copyTextToClipboard (const String& clipText)
{
    localClipboardContent = clipText;

    X11Symbols::getInstance()->xSetSelectionOwner (display, XA_PRIMARY,      juce_messageWindowHandle, CurrentTime);
    X11Symbols::getInstance()->xSetSelectionOwner (display, atoms.clipboard, juce_messageWindowHandle, CurrentTime);
}

String XWindowSystem::getTextFromClipboard() const
{
    /* 1) try to read from the "CLIPBOARD" selection first (the "high
       level" clipboard that is supposed to be filled by ctrl-C
       etc). When a clipboard manager is running, the content of this
       selection is preserved even when the original selection owner
       exits.

       2) and then try to read from "PRIMARY" selection (the "legacy" selection
       filled by good old x11 apps such as xterm)
    */

    auto getContentForSelection = [this] (Atom selectionAtom) -> String
    {
        auto selectionOwner = X11Symbols::getInstance()->xGetSelectionOwner (display, selectionAtom);

        if (selectionOwner == None)
            return {};

        if (selectionOwner == juce_messageWindowHandle)
            return localClipboardContent;

        String content;

        if (! ClipboardHelpers::requestSelectionContent (display, content, selectionAtom, atoms.utf8String))
            ClipboardHelpers::requestSelectionContent (display, content, selectionAtom, XA_STRING);

        return content;
    };

    auto content = getContentForSelection (atoms.clipboard);

    if (content.isEmpty())
        content = getContentForSelection (XA_PRIMARY);

    return content;
}

//==============================================================================
::Window XWindowSystem::findTopLevelWindowOf (::Window w) const
{
    if (w == 0)
        return 0;

    Window* windowList = nullptr;
    uint32 windowListSize = 0;
    Window parent, root;

    XWindowSystemUtilities::ScopedXLock xLock;
    const auto result = X11Symbols::getInstance()->xQueryTree (display, w, &root, &parent, &windowList, &windowListSize);
    const auto deleter = makeXFreePtr (windowList);

    if (result == 0)
        return 0;

    if (parent == root)
        return w;

    return findTopLevelWindowOf (parent);
}

// The window manager marks the top-level windows it manages with WM_STATE, which distinguishes a
// client window from the frame it may have been reparented into.
::Window XWindowSystem::findTopLevelClientWindowOf (::Window w) const
{
    XWindowSystemUtilities::ScopedXLock xLock;

    for (auto current = w; current != 0;)
    {
        XWindowSystemUtilities::GetXProperty prop (display, current, atoms.state, 0, 2, false, atoms.state);

        if (prop.success && prop.numItems > 0)
            return current;

        Window* windowList = nullptr;
        uint32 windowListSize = 0;
        Window parent, root;

        const auto result = X11Symbols::getInstance()->xQueryTree (display, current, &root, &parent, &windowList, &windowListSize);
        const auto deleter = makeXFreePtr (windowList);

        if (result == 0)
            return w;

        if (parent == root)
            return current;

        current = parent;
    }

    return w;
}

bool XWindowSystem::isParentWindowOf (::Window windowH, ::Window possibleChild) const
{
    if (windowH == 0 || possibleChild == 0)
        return false;

    if (possibleChild == windowH)
        return true;

    Window* windowList = nullptr;
    uint32 windowListSize = 0;
    Window parent, root;

    XWindowSystemUtilities::ScopedXLock xLock;
    const auto result = X11Symbols::getInstance()->xQueryTree (display, possibleChild, &root, &parent, &windowList, &windowListSize);
    const auto deleter = makeXFreePtr (windowList);

    if (result == 0 || parent == root)
        return false;

    return isParentWindowOf (windowH, parent);
}

bool XWindowSystem::isFrontWindow (::Window windowH) const
{
    jassert (windowH != 0);

    Window* windowList = nullptr;
    uint32 windowListSize = 0;

    XWindowSystemUtilities::ScopedXLock xLock;
    Window parent;
    auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));

    const auto queryResult = X11Symbols::getInstance()->xQueryTree (display, root, &root, &parent, &windowList, &windowListSize);
    const auto deleter = makeXFreePtr (windowList);

    if (queryResult == 0)
        return false;

    for (int i = (int) windowListSize; --i >= 0;)
    {
        if (auto* peer = dynamic_cast<X11ComponentPeer*> (getPeerFor (windowList[i])))
            return peer == dynamic_cast<X11ComponentPeer*> (getPeerFor (windowH));
    }

    return false;
}

void XWindowSystem::xchangeProperty (::Window windowH, Atom property, Atom type, int format, const void* data, int numElements) const
{
    jassert (windowH != 0);

    X11Symbols::getInstance()->xChangeProperty (display, windowH, property, type, format, PropModeReplace, (const unsigned char*) data, numElements);
}

void XWindowSystem::removeWindowDecorations (::Window windowH) const
{
    jassert (windowH != 0);

    auto hints = XWindowSystemUtilities::Atoms::getIfExists (display, "_MOTIF_WM_HINTS");

    if (hints != None)
    {
        MotifWmHints motifHints;
        zerostruct (motifHints);

        motifHints.flags = MotifWmHints::flagDecorations;
        motifHints.decorations = 0;

        XWindowSystemUtilities::ScopedXLock xLock;
        xchangeProperty (windowH, hints, hints, 32, &motifHints, 4);
    }

    hints = XWindowSystemUtilities::Atoms::getIfExists (display, "_WIN_HINTS");

    if (hints != None)
    {
        long gnomeHints = 0;

        XWindowSystemUtilities::ScopedXLock xLock;
        xchangeProperty (windowH, hints, hints, 32, &gnomeHints, 1);
    }

    hints = XWindowSystemUtilities::Atoms::getIfExists (display, "KWM_WIN_DECORATION");

    if (hints != None)
    {
        long kwmHints = 2; /*KDE_tinyDecoration*/

        XWindowSystemUtilities::ScopedXLock xLock;
        xchangeProperty (windowH, hints, hints, 32, &kwmHints, 1);
    }

    hints = XWindowSystemUtilities::Atoms::getIfExists (display, "_KDE_NET_WM_WINDOW_TYPE_OVERRIDE");

    if (hints != None)
    {
        XWindowSystemUtilities::ScopedXLock xLock;
        xchangeProperty (windowH, atoms.windowType, XA_ATOM, 32, &hints, 1);
    }
}

static void addAtomIfExists (bool condition, const char* key, ::Display* display, std::vector<Atom>& atoms)
{
    if (condition)
    {
        auto atom = XWindowSystemUtilities::Atoms::getIfExists (display, key);

        if (atom != None)
            atoms.push_back (atom);
    }
}

void XWindowSystem::setMinimiseAllowed (::Window windowH, int styleFlags, bool allowed) const
{
    jassert (windowH != 0);

    if ((styleFlags & ComponentPeer::windowHasTitleBar) != 0)
    {
        addWindowButtons (windowH, allowed ? styleFlags : styleFlags & ~ComponentPeer::windowHasMinimiseButton);
        return;
    }

    const auto motifAtom = XWindowSystemUtilities::Atoms::getIfExists (display, "_MOTIF_WM_HINTS");

    if (motifAtom == None)
        return;

    MotifWmHints motifHints;
    zerostruct (motifHints);

    // A window manager may minimise a window that has no decorations, unless the window lists
    // the functions that it supports.
    motifHints.flags = MotifWmHints::flagDecorations;

    if (! allowed)
        motifHints.flags |= MotifWmHints::flagFunctions;

    motifHints.functions = MotifWmHints::functionResize | MotifWmHints::functionMove
                         | MotifWmHints::functionMaximise | MotifWmHints::functionClose;

    XWindowSystemUtilities::ScopedXLock xLock;
    xchangeProperty (windowH, motifAtom, motifAtom, 32, &motifHints, 5);
}

void XWindowSystem::addWindowButtons (::Window windowH, int styleFlags) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::ScopedXLock xLock;
    auto motifAtom = XWindowSystemUtilities::Atoms::getIfExists (display, "_MOTIF_WM_HINTS");

    if (motifAtom != None)
    {
        MotifWmHints motifHints;
        zerostruct (motifHints);

        motifHints.flags = MotifWmHints::flagFunctions | MotifWmHints::flagDecorations;
        motifHints.decorations = MotifWmHints::decorationBorder | MotifWmHints::decorationTitle | MotifWmHints::decorationMenu;

        motifHints.functions = MotifWmHints::functionMove;

        if ((styleFlags & ComponentPeer::windowHasCloseButton) != 0)
            motifHints.functions |= MotifWmHints::functionClose;

        if ((styleFlags & ComponentPeer::windowHasMinimiseButton) != 0)
        {
            motifHints.functions |= MotifWmHints::functionMinimise;
            motifHints.decorations |= MotifWmHints::decorationMinimise;
        }

        if ((styleFlags & ComponentPeer::windowHasMaximiseButton) != 0)
        {
            motifHints.functions |= MotifWmHints::functionMaximise;
            motifHints.decorations |= MotifWmHints::decorationMaximise;
        }

        if ((styleFlags & ComponentPeer::windowIsResizable) != 0)
        {
            motifHints.functions |= MotifWmHints::functionResize;
            motifHints.decorations |= MotifWmHints::decorationResizeHandle;
        }

        xchangeProperty (windowH, motifAtom, motifAtom, 32, &motifHints, 5);
    }

    auto actionsAtom = XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_WM_ALLOWED_ACTIONS");

    if (actionsAtom != None)
    {
        std::vector<Atom> netHints;

        addAtomIfExists ((styleFlags & ComponentPeer::windowIsResizable)       != 0, "_NET_WM_ACTION_RESIZE",     display, netHints);
        addAtomIfExists ((styleFlags & ComponentPeer::windowHasMaximiseButton) != 0, "_NET_WM_ACTION_FULLSCREEN", display, netHints);
        addAtomIfExists ((styleFlags & ComponentPeer::windowHasMinimiseButton) != 0, "_NET_WM_ACTION_MINIMIZE",   display, netHints);
        addAtomIfExists ((styleFlags & ComponentPeer::windowHasCloseButton)    != 0, "_NET_WM_ACTION_CLOSE",      display, netHints);

        auto numHints = (int) netHints.size();

        if (numHints > 0)
            xchangeProperty (windowH, actionsAtom, XA_ATOM, 32, netHints.data(), numHints);
    }
}

void XWindowSystem::setWindowType (::Window windowH, int styleFlags) const
{
    jassert (windowH != 0);

    if (atoms.windowType != None)
    {
        const auto isTemporary = (styleFlags & ComponentPeer::windowIsTemporary) != 0;
        const auto hint = XWindowSystemUtilities::Atoms::getIfExists (display, isTemporary ? "_NET_WM_WINDOW_TYPE_COMBO"
                                                                                           : "_NET_WM_WINDOW_TYPE_NORMAL");

        if (hint != None)
            xchangeProperty (windowH, atoms.windowType, XA_ATOM, 32, &hint, 1);
    }

    if (atoms.windowState != None)
    {
        std::vector<Atom> netStateHints;

        addAtomIfExists ((styleFlags & ComponentPeer::windowAppearsOnTaskbar) == 0, "_NET_WM_STATE_SKIP_TASKBAR", display, netStateHints);
        addAtomIfExists (getPeerFor (windowH)->getComponent().isAlwaysOnTop(),      "_NET_WM_STATE_ABOVE",        display, netStateHints);

        auto numHints = (int) netStateHints.size();

        if (numHints > 0)
            xchangeProperty (windowH, atoms.windowState, XA_ATOM, 32, netStateHints.data(), numHints);
    }
}

void XWindowSystem::initialisePointerMap()
{
    const auto numButtons = X11Symbols::getInstance()->xGetPointerMapping (display, nullptr, 0);
    std::fill_n (pointerMap, std::size (pointerMap), Keys::NoButton);

    constexpr unsigned char twoButtons[] { Keys::LeftButton, Keys::RightButton };
    constexpr unsigned char moreButtons[] { Keys::LeftButton,
                                            Keys::MiddleButton,
                                            Keys::RightButton,
                                            Keys::WheelUp,
                                            Keys::WheelDown,
                                            Keys::WheelLeft,
                                            Keys::WheelRight,
                                            Keys::BackButton,
                                            Keys::ForwardButton };
    static_assert (std::size (moreButtons) >= std::size (decltype (pointerMap){}));

    auto* sourceArray = numButtons == 2 ? twoButtons : moreButtons;
    const auto numToCopy = jmin (numButtons, (int) std::size (pointerMap));
    std::copy (sourceArray, sourceArray + numToCopy, pointerMap);
}

void XWindowSystem::deleteIconPixmaps (::Window windowH) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::ScopedXLock xLock;

    if (auto wmHints = makeXFreePtr (X11Symbols::getInstance()->xGetWMHints (display, windowH)))
    {
        if ((wmHints->flags & IconPixmapHint) != 0)
        {
            wmHints->flags &= ~IconPixmapHint;
            X11Symbols::getInstance()->xFreePixmap (display, wmHints->icon_pixmap);
        }

        if ((wmHints->flags & IconMaskHint) != 0)
        {
            wmHints->flags &= ~IconMaskHint;
            X11Symbols::getInstance()->xFreePixmap (display, wmHints->icon_mask);
        }

        X11Symbols::getInstance()->xSetWMHints (display, windowH, wmHints.get());
    }
}

// Alt and Num lock are not defined by standard X modifier constants: check what they're mapped to
void XWindowSystem::updateModifierMappings() const
{
    XWindowSystemUtilities::ScopedXLock xLock;
    auto altLeftCode = X11Symbols::getInstance()->xKeysymToKeycode (display, XK_Alt_L);
    auto numLockCode = X11Symbols::getInstance()->xKeysymToKeycode (display, XK_Num_Lock);

    Keys::AltMask = 0;
    Keys::NumLockMask = 0;

    if (auto mapping = makeDeletedPtr (X11Symbols::getInstance()->xGetModifierMapping (display),
                                       [] (XModifierKeymap* mk) { X11Symbols::getInstance()->xFreeModifiermap (mk); }))
    {
        for (int modifierIdx = 0; modifierIdx < 8; ++modifierIdx)
        {
            for (int keyIndex = 0; keyIndex < mapping->max_keypermod; ++keyIndex)
            {
                auto key = mapping->modifiermap[(modifierIdx * mapping->max_keypermod) + keyIndex];

                if (key == altLeftCode)
                    Keys::AltMask = 1 << modifierIdx;
                else if (key == numLockCode)
                    Keys::NumLockMask = 1 << modifierIdx;
            }
        }
    }
}

long XWindowSystem::getUserTime (::Window windowH) const
{
    jassert (windowH != 0);

    XWindowSystemUtilities::GetXProperty prop (display, windowH, atoms.userTime, 0, 65536, false, XA_CARDINAL);

    if (! prop.success)
        return 0;

    long result = 0;
    std::memcpy (&result, prop.data, sizeof (long));

    return result;
}

void XWindowSystem::initialiseXSettings()
{
    xSettings = XWindowSystemUtilities::XSettings::createXSettings (display);

    if (xSettings != nullptr)
        X11Symbols::getInstance()->xSelectInput (display,
                                                 xSettings->getSettingsWindow(),
                                                 StructureNotifyMask | PropertyChangeMask);
}

XWindowSystem::DisplayVisuals::DisplayVisuals (::Display* xDisplay)
{
    auto findVisualWithDepthOrNull = [&] (int desiredDepth) -> Visual*
    {
        int matchedDepth = 0;
        auto* visual = Visuals::findVisualFormat (xDisplay, desiredDepth, matchedDepth);

        if (desiredDepth == matchedDepth)
            return visual;

        return nullptr;
    };

    visual16Bit = findVisualWithDepthOrNull (16);
    visual24Bit = findVisualWithDepthOrNull (24);
    visual32Bit = findVisualWithDepthOrNull (32);
}

XWindowSystem::VisualAndDepth XWindowSystem::DisplayVisuals::getBestVisualForWindow (bool isSemiTransparent) const
{
    if (isSemiTransparent && visual32Bit != nullptr)
        return { visual32Bit, 32 };

    if (visual24Bit != nullptr)
        return { visual24Bit, 24 };

    if (visual32Bit != nullptr)
        return { visual32Bit, 32 };

    // No visual available!
    jassert (visual16Bit != nullptr);

    return { visual16Bit, 16 };
}

bool XWindowSystem::DisplayVisuals::isValid() const noexcept
{
    return (visual32Bit != nullptr || visual24Bit != nullptr || visual16Bit != nullptr);
}

//==============================================================================
bool XWindowSystem::initialiseXDisplay()
{
    jassert (display == nullptr);

    String displayName (getenv ("DISPLAY"));

    if (displayName.isEmpty())
        displayName = ":0.0";

    // it seems that on some systems XOpenDisplay will occasionally
    // fail the first time, but succeed on a second attempt
    for (int retries = 2; --retries >= 0;)
    {
        display = X11Symbols::getInstance()->xOpenDisplay (displayName.toUTF8());

        if (display != nullptr)
            break;
    }

    // No X Server running
    if (display == nullptr)
        return false;

   #if JUCE_DEBUG_XERRORS_SYNCHRONOUSLY
    X11Symbols::getInstance()->xSynchronize (display, True);
   #endif

    // Create a context to store user data associated with Windows we create
    windowHandleXContext = (XContext) X11Symbols::getInstance()->xrmUniqueQuark();

    // Create our message window (this will never be mapped)
    auto screen = X11Symbols::getInstance()->xDefaultScreen (display);
    auto root = X11Symbols::getInstance()->xRootWindow (display, screen);
    X11Symbols::getInstance()->xSelectInput (display, root, StructureNotifyMask | SubstructureNotifyMask | PropertyChangeMask);
    screenWidth = X11Symbols::getInstance()->xDisplayWidth (display, screen);

   #if JUCE_USE_XINPUT
    XInputHelpers::registerForDeviceChanges (display, root);
   #endif

    // We're only interested in client messages for this window, which are always sent
    XSetWindowAttributes swa;
    swa.event_mask = NoEventMask;
    juce_messageWindowHandle = X11Symbols::getInstance()->xCreateWindow (display, root,
                                                                         0, 0, 1, 1, 0, 0, InputOnly,
                                                                         X11Symbols::getInstance()->xDefaultVisual (display, screen),
                                                                         CWEventMask, &swa);

    X11Symbols::getInstance()->xSync (display, False);

    atoms = XWindowSystemUtilities::Atoms (display);

    initialisePointerMap();
    updateModifierMappings();
    initialiseXSettings();

   #if JUCE_USE_XSHM
    if (XSHMHelpers::isShmAvailable (display))
        shmCompletionEvent = X11Symbols::getInstance()->xShmGetEventBase (display) + ShmCompletion;
   #endif

    displayVisuals = std::make_unique<DisplayVisuals> (display);

    if (! displayVisuals->isValid())
    {
        Logger::outputDebugString ("ERROR: System doesn't support 32, 24 or 16 bit RGB display.\n");
        return false;
    }

    // Setup input event handler
    LinuxEventLoop::registerFdCallback (X11Symbols::getInstance()->xConnectionNumber (display),
                                        [this] (int) { dispatchPendingEvents(); });

    previousAfterFunction = X11Symbols::getInstance()->xSetAfterFunction (display, afterXRequest);

    return true;
}

void XWindowSystem::dispatchPendingEvents()
{
    do
    {
        XEvent evt;

        {
            XWindowSystemUtilities::ScopedXLock xLock;

            if (! X11Symbols::getInstance()->xPending (display))
                return;

            X11Symbols::getInstance()->xNextEvent (display, &evt);
        }

        if (evt.type == SelectionRequest && evt.xany.window == juce_messageWindowHandle)
            ClipboardHelpers::handleSelection (evt.xselectionrequest);
        else if (evt.xany.window != juce_messageWindowHandle)
            windowMessageReceive (evt);

    } while (display != nullptr);
}

// The X11 event loop wakes when the X server sends something and dispatches the events it finds.
// When Xlib waits for the reply to a request, it reads everything the server has sent, keeps any
// events in its own queue, and leaves nothing for the event loop to wake up for. Those events
// then wait until the server sends something else. For example, when a plug-in host moves its
// window, the server reports the move with a ConfigureNotify, but if a timer has just asked for
// a window's position, that report is read along with the reply, and the child windows that follow
// the host stay put until the server sends something else, such as a mouse movement. Posting a
// dispatch from here, after each request, moves them straight away.
int XWindowSystem::afterXRequest (::Display* d)
{
    auto* instance = getInstanceWithoutCreating();

    if (instance == nullptr)
        return 0;

    // Events that arrived just after a reply have been read too, but aren't in Xlib's queue yet
    if (0 < X11Symbols::getInstance()->xEventsQueued (d, QueuedAfterReading)
        && ! instance->dispatchPosted.exchange (true))
    {
        const auto posted = MessageManager::callAsync ([]
        {
            if (auto* i = getInstanceWithoutCreating())
            {
                // Cleared before draining, so that events queued after the drain's last check
                // trigger another post.
                i->dispatchPosted = false;
                i->dispatchPendingEvents();
            }
        });

        if (! posted)
            instance->dispatchPosted = false;
    }

    return instance->previousAfterFunction != nullptr ? instance->previousAfterFunction (d) : 0;
}

void XWindowSystem::destroyXDisplay()
{
    if (xIsAvailable)
    {
        jassert (display != nullptr);

        {
            XWindowSystemUtilities::ScopedXLock xLock;

            X11Symbols::getInstance()->xDestroyWindow (display, juce_messageWindowHandle);
            juce_messageWindowHandle = 0;
            X11Symbols::getInstance()->xSync (display, True);
        }

        X11Symbols::getInstance()->xSetAfterFunction (display, previousAfterFunction);
        LinuxEventLoop::unregisterFdCallback (X11Symbols::getInstance()->xConnectionNumber (display));

        {
            XWindowSystemUtilities::ScopedXLock xLock;
            X11Symbols::getInstance()->xCloseDisplay (display);
            display = nullptr;
            displayVisuals = nullptr;
        }
    }
}

//==============================================================================
::Window juce_createKeyProxyWindow (ComponentPeer* peer);
::Window juce_createKeyProxyWindow (ComponentPeer* peer)
{
    return XWindowSystem::getInstance()->createKeyProxy ((::Window) peer->getNativeHandle());
}

void juce_deleteKeyProxyWindow (::Window keyProxy);
void juce_deleteKeyProxyWindow (::Window keyProxy)
{
    XWindowSystem::getInstance()->deleteKeyProxy (keyProxy);
}

//==============================================================================
template <typename PosType>
static Point<float> getLogicalMousePos (Point<PosType> pt, const X11ComponentPeer& peer) noexcept
{
    return pt.toFloat() / peer.getPlatformScaleFactor();
}

static int64 getEventTime (::Time t)
{
    static int64 eventTimeOffset = 0x12345678;
    auto thisMessageTime = (int64) t;

    if (eventTimeOffset == 0x12345678)
        eventTimeOffset = Time::currentTimeMillis() - thisMessageTime;

    return eventTimeOffset + thisMessageTime;
}

void XWindowSystem::handleWindowMessage (X11ComponentPeer* peer, XEvent& event) const
{
    const auto isInputEvent = std::invoke ([type = event.xany.type]
    {
        switch (type)
        {
            case KeyPressEventType:
            case KeyRelease:
            case ButtonPress:
            case ButtonRelease:
            case MotionNotify:
                return true;
        }

        return false;
    });

    if (isInputEvent)
        LinuxInputState::get().inputReceived (peer->getComponent());

    switch (event.xany.type)
    {
        case KeyPressEventType:     handleKeyPressEvent        (peer, event.xkey);                     break;
        case KeyRelease:            handleKeyReleaseEvent      (peer, event.xkey);                     break;
        case ButtonPress:           handleButtonPressEvent     (peer, event.xbutton);                  break;
        case ButtonRelease:         handleButtonReleaseEvent   (peer, event.xbutton);                  break;
        case MotionNotify:          handleMotionNotifyEvent    (peer, event.xmotion);                  break;
        case EnterNotify:           handleEnterNotifyEvent     (peer, event.xcrossing);                break;
        case LeaveNotify:           handleLeaveNotifyEvent     (peer, event.xcrossing);                break;
        case FocusIn:               handleFocusInEvent         (peer);                                 break;
        case FocusOut:              handleFocusOutEvent        (peer);                                 break;
        case Expose:                handleExposeEvent          (peer, event.xexpose);                  break;
        case MappingNotify:         handleMappingNotify        (event.xmapping);                       break;
        case ClientMessage:         handleClientMessageEvent   (peer, event.xclient, event);           break;
        case SelectionNotify:       dragAndDropStateMap[peer].handleDragAndDropSelection (event);      break;
        case ConfigureNotify:       handleConfigureNotifyEvent (peer, event.xconfigure);               break;
        case ReparentNotify:        handleReparentNotify       (peer, event.xreparent);                break;
        case GravityNotify:         handleGravityNotify (peer);                                        break;
        case SelectionClear:        dragAndDropStateMap[peer].handleExternalSelectionClear();          break;
        case SelectionRequest:      dragAndDropStateMap[peer].handleExternalSelectionRequest (event);  break;
        case PropertyNotify:        propertyNotifyEvent        (peer, event.xproperty);                break;

        case CirculateNotify:
        case CreateNotify:
        case DestroyNotify:
        case UnmapNotify:
            break;

        case MapNotify:
            // An embedder such as a system tray maps a window that was handed to it. A window that
            // was mapped by its peer may have been hidden again before this event arrived.
            if (! peer->hasRequestedMapping)
                peer->getComponent().setVisible (true);

            if (ComponentPeer::isValidPeer (peer))
                peer->handleBroughtToFront();

            break;

        default:
           #if JUCE_USE_XSHM
            if (XSHMHelpers::isShmAvailable (display))
            {
                XWindowSystemUtilities::ScopedXLock xLock;

                if (event.xany.type == shmCompletionEvent)
                    XWindowSystem::getInstance()->removePendingPaintForWindow ((::Window) peer->getNativeHandle());
            }
           #endif
            break;
    }
}

void XWindowSystem::handleKeyPressEvent (X11ComponentPeer* peer, XKeyEvent& keyEvent) const
{
    auto oldMods = ModifierKeys::getCurrentModifiers();
    Keys::refreshStaleModifierKeys();

    char utf8 [64] = { 0 };
    juce_wchar unicodeChar = 0;
    int keyCode = 0;
    bool keyDownChange = false;
    KeySym sym;

    {
        XWindowSystemUtilities::ScopedXLock xLock;
        updateKeyStates ((int) keyEvent.keycode, true);

        String oldLocale (::setlocale (LC_ALL, nullptr));
        ::setlocale (LC_ALL, "");
        X11Symbols::getInstance()->xLookupString (&keyEvent, utf8, sizeof (utf8), &sym, nullptr);

        if (oldLocale.isNotEmpty())
            ::setlocale (LC_ALL, oldLocale.toRawUTF8());

        unicodeChar = *CharPointer_UTF8 (utf8);
        keyCode = (int) unicodeChar;

        if (keyCode < 0x20)
            keyCode = (int) X11Symbols::getInstance()->xkbKeycodeToKeysym (display, (::KeyCode) keyEvent.keycode, 0,
                                                                           ModifierKeys::getCurrentModifiers().isShiftDown() ? 1 : 0);

        keyDownChange = (sym != NoSymbol) && ! updateKeyModifiersFromSym (sym, true);
    }

    const auto translation = KeySymTranslation::translateKeySymToKeyPress ((uint32_t) sym, keyCode, utf8[0] != 0);
    keyCode = translation.keyCode;
    const auto keyPressed = translation.keyPressed;

    if (oldMods != ModifierKeys::getCurrentModifiers())
        peer->handleModifierKeysChange();

    if (keyDownChange)
        peer->handleKeyUpOrDown (true);

    if (keyPressed)
        peer->handleKeyPress (keyCode, unicodeChar);
}

void XWindowSystem::handleKeyReleaseEvent (X11ComponentPeer* peer, const XKeyEvent& keyEvent) const
{
    auto isKeyReleasePartOfAutoRepeat = [&]() -> bool
    {
        if (X11Symbols::getInstance()->xPending (display))
        {
            XEvent e;
            X11Symbols::getInstance()->xPeekEvent (display, &e);

            // Look for a subsequent key-down event with the same timestamp and keycode
            return e.type           == KeyPressEventType
                  && e.xkey.keycode == keyEvent.keycode
                  && e.xkey.time    == keyEvent.time;
        }

        return false;
    }();

    if (! isKeyReleasePartOfAutoRepeat)
    {
        updateKeyStates ((int) keyEvent.keycode, false);
        KeySym sym;

        {
            XWindowSystemUtilities::ScopedXLock xLock;
            sym = X11Symbols::getInstance()->xkbKeycodeToKeysym (display, (::KeyCode) keyEvent.keycode, 0, 0);
        }

        auto oldMods = ModifierKeys::getCurrentModifiers();
        auto keyDownChange = (sym != NoSymbol) && ! updateKeyModifiersFromSym (sym, false);

        if (oldMods != ModifierKeys::getCurrentModifiers())
            peer->handleModifierKeysChange();

        if (keyDownChange)
            peer->handleKeyUpOrDown (false);
    }
}

void XWindowSystem::handleWheelEvent (X11ComponentPeer* peer, int64 eventTime, Point<float> logicalMousePos, float stepsX, float stepsY, bool isSmooth) const
{
    constexpr auto wheelStep = 50.0f / 256.0f;

    MouseWheelDetails wheel;
    wheel.deltaX = stepsX * wheelStep;
    wheel.deltaY = stepsY * wheelStep;
    wheel.isReversed = false;
    wheel.isSmooth = isSmooth;
    wheel.isInertial = false;

    peer->handleMouseWheel (MouseInputSource::InputSourceType::mouse, logicalMousePos, eventTime, wheel);
}

void XWindowSystem::handleButtonPressEvent (X11ComponentPeer* peer, int64 eventTime, Point<float> logicalMousePos, int buttonModifierFlag) const
{
    ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withFlags (buttonModifierFlag);
    peer->toFront (true);
    peer->handleMouseEvent (MouseInputSource::InputSourceType::mouse, logicalMousePos,
                            ModifierKeys::getCurrentModifiers(), MouseInputSource::defaultPressure,
                            MouseInputSource::defaultOrientation, eventTime, {});
}

void XWindowSystem::handleButtonPressEvent (X11ComponentPeer* peer, int state, int button, ::Time time, Point<double> pt) const
{
    updateKeyModifiers (state);

    auto mapIndex = (uint32) (button - Button1);

    if (mapIndex < (uint32) numElementsInArray (pointerMap))
    {
        const auto eventTime = getEventTime (time);
        const auto eventPos = getLogicalMousePos (pt, *peer);

        switch (pointerMap[mapIndex])
        {
            case Keys::WheelUp:         handleWheelEvent (peer, eventTime, eventPos,  0.0f,  1.0f, false); break;
            case Keys::WheelDown:       handleWheelEvent (peer, eventTime, eventPos,  0.0f, -1.0f, false); break;
            case Keys::WheelLeft:       handleWheelEvent (peer, eventTime, eventPos,  1.0f,  0.0f, false); break;
            case Keys::WheelRight:      handleWheelEvent (peer, eventTime, eventPos, -1.0f,  0.0f, false); break;
            case Keys::LeftButton:      handleButtonPressEvent (peer, eventTime, eventPos, ModifierKeys::leftButtonModifier); break;
            case Keys::RightButton:     handleButtonPressEvent (peer, eventTime, eventPos, ModifierKeys::rightButtonModifier); break;
            case Keys::MiddleButton:    handleButtonPressEvent (peer, eventTime, eventPos, ModifierKeys::middleButtonModifier); break;
            case Keys::BackButton:      handleButtonPressEvent (peer, eventTime, eventPos, ModifierKeys::backButtonModifier); break;
            case Keys::ForwardButton:   handleButtonPressEvent (peer, eventTime, eventPos, ModifierKeys::forwardButtonModifier); break;

            default: break;
        }
    }
}

void XWindowSystem::handleButtonPressEvent (X11ComponentPeer* peer, const XButtonPressedEvent& buttonPressEvent) const
{
    handleButtonPressEvent (peer, (int) buttonPressEvent.state, (int) buttonPressEvent.button, buttonPressEvent.time,
                            Point { buttonPressEvent.x, buttonPressEvent.y }.toDouble());
}

void XWindowSystem::handleButtonReleaseEvent (X11ComponentPeer* peer, int state, int button, ::Time time, Point<double> pt) const
{
    updateKeyModifiers (state);

    if (peer->getParentWindow() != 0)
        peer->updateWindowBounds();

    auto mapIndex = (uint32) (button - Button1);

    if (mapIndex < (uint32) numElementsInArray (pointerMap))
    {
        switch (pointerMap[mapIndex])
        {
            case Keys::LeftButton:      ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withoutFlags (ModifierKeys::leftButtonModifier);    break;
            case Keys::RightButton:     ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withoutFlags (ModifierKeys::rightButtonModifier);   break;
            case Keys::MiddleButton:    ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withoutFlags (ModifierKeys::middleButtonModifier);  break;
            case Keys::BackButton:      ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withoutFlags (ModifierKeys::backButtonModifier);    break;
            case Keys::ForwardButton:   ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withoutFlags (ModifierKeys::forwardButtonModifier); break;

            default: break;
        }
    }

    auto& dragState = dragAndDropStateMap[peer];

    if (dragState.isDragging())
        dragState.handleExternalDragButtonReleaseEvent();

    peer->handleMouseEvent (MouseInputSource::InputSourceType::mouse, getLogicalMousePos (pt, *peer),
                            ModifierKeys::getCurrentModifiers(), MouseInputSource::defaultPressure, MouseInputSource::defaultOrientation, getEventTime (time));
}

void XWindowSystem::handleButtonReleaseEvent (X11ComponentPeer* peer, const XButtonPressedEvent& buttonPressEvent) const
{
    handleButtonReleaseEvent (peer, (int) buttonPressEvent.state, (int) buttonPressEvent.button, buttonPressEvent.time,
                              Point { buttonPressEvent.x, buttonPressEvent.y }.toDouble());
}

void XWindowSystem::handleMotionNotifyEvent (X11ComponentPeer* peer, int state, ::Time time, Point<double> pt) const
{
    updateKeyModifiers (state);
    Keys::refreshStaleMouseKeys();

    auto& dragState = dragAndDropStateMap[peer];

    if (dragState.isDragging())
        dragState.handleExternalDragMotionNotify();

    peer->handleMouseEvent (MouseInputSource::InputSourceType::mouse, getLogicalMousePos (pt, *peer),
                            ModifierKeys::getCurrentModifiers(), MouseInputSource::defaultPressure,
                            MouseInputSource::defaultOrientation, getEventTime (time));
}

void XWindowSystem::handleMotionNotifyEvent (X11ComponentPeer* peer, const XPointerMovedEvent& movedEvent) const
{
    handleMotionNotifyEvent (peer, (int) movedEvent.state, movedEvent.time,
                             Point { movedEvent.x, movedEvent.y }.toDouble());
}

void XWindowSystem::handleEnterNotifyEvent (X11ComponentPeer* peer, const XEnterWindowEvent& enterEvent) const
{
    LinuxInputState::get().pointerEntered (LinuxInputBackend::x11);
    peer->containsPointer = true;

   #if JUCE_USE_XINPUT
    XInputHelpers::updateScrollAxes (display);
   #endif

    if (peer->getParentWindow() != 0)
        peer->updateWindowBounds();

    if (! ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown())
    {
        updateKeyModifiers ((int) enterEvent.state);
        peer->handleMouseEvent (MouseInputSource::InputSourceType::mouse, getLogicalMousePos (Point { enterEvent.x, enterEvent.y }, *peer),
                                ModifierKeys::getCurrentModifiers(), MouseInputSource::defaultPressure,
                                MouseInputSource::defaultOrientation, getEventTime (enterEvent.time));
    }
}

void XWindowSystem::handleLeaveNotifyEvent (X11ComponentPeer* peer, const XLeaveWindowEvent& leaveEvent) const
{
    // Suppress the normal leave if we've got a pointer grab, or if
    // it's a bogus one caused by clicking a mouse button when running
    // in a Window manager
    if (((! ModifierKeys::getCurrentModifiers().isAnyMouseButtonDown()) && leaveEvent.mode == NotifyNormal)
         || leaveEvent.mode == NotifyUngrab)
    {
        peer->containsPointer = false;
        updateKeyModifiers ((int) leaveEvent.state);
        peer->handleMouseEvent (MouseInputSource::InputSourceType::mouse, getLogicalMousePos (Point { leaveEvent.x, leaveEvent.y }, *peer),
                                ModifierKeys::getCurrentModifiers(), MouseInputSource::defaultPressure,
                                MouseInputSource::defaultOrientation, getEventTime (leaveEvent.time));
    }
}

void XWindowSystem::handleFocusInEvent (X11ComponentPeer* peer) const
{
    LinuxInputState::get().keyboardEntered (LinuxInputBackend::x11);
    peer->isActiveApplication = true;

    if (isFocused ((::Window) peer->getNativeHandle()) && ! peer->focused)
    {
        peer->focused = true;

        // The modifier keys may have changed while another window held the keyboard.
        getNativeRealtimeModifiers();
        peer->handleFocusGain();
    }
}

void XWindowSystem::handleFocusOutEvent (X11ComponentPeer* peer) const
{
    if (! isFocused ((::Window) peer->getNativeHandle()) && peer->focused)
    {
        peer->focused = false;
        peer->isActiveApplication = false;

        peer->handleFocusLoss();
    }
}

void XWindowSystem::handleExposeEvent (X11ComponentPeer* peer, XExposeEvent& exposeEvent) const
{
    // Batch together all pending expose events
    XEvent nextEvent;
    XWindowSystemUtilities::ScopedXLock xLock;

    // if we have opengl contexts then just repaint them all
    // regardless if this is really necessary
    peer->repaintOpenGLContexts();

    auto windowH = (::Window) peer->getNativeHandle();

    if (exposeEvent.window != windowH)
    {
        Window child;
        X11Symbols::getInstance()->xTranslateCoordinates (display, exposeEvent.window, windowH,
                                                          exposeEvent.x, exposeEvent.y, &exposeEvent.x, &exposeEvent.y,
                                                          &child);
    }

    // exposeEvent is in local window local coordinates so do not convert with
    // physicalToScaled, but rather use currentScaleFactor
    auto currentScaleFactor = peer->getPlatformScaleFactor();

    peer->repaint (Rectangle<int> (exposeEvent.x, exposeEvent.y,
                                   exposeEvent.width, exposeEvent.height) / currentScaleFactor);

    while (X11Symbols::getInstance()->xEventsQueued (display, QueuedAfterFlush) > 0)
    {
        X11Symbols::getInstance()->xPeekEvent (display, &nextEvent);

        if (nextEvent.type != Expose || nextEvent.xany.window != exposeEvent.window)
            break;

        X11Symbols::getInstance()->xNextEvent (display, &nextEvent);
        auto& nextExposeEvent = (XExposeEvent&) nextEvent.xexpose;

        peer->repaint (Rectangle<int> (nextExposeEvent.x, nextExposeEvent.y,
                                       nextExposeEvent.width, nextExposeEvent.height) / currentScaleFactor);
    }
}

void XWindowSystem::dismissBlockingModals (X11ComponentPeer* peer) const
{
    if (peer->getComponent().isCurrentlyBlockedByAnotherModalComponent())
        if (auto* currentModalComp = Component::getCurrentlyModalComponent())
            if (auto* otherPeer = currentModalComp->getPeer())
                if ((otherPeer->getStyleFlags() & ComponentPeer::windowIsTemporary) != 0)
                    currentModalComp->inputAttemptWhenModal();
}

void XWindowSystem::handleConfigureNotifyEvent (X11ComponentPeer* peer, XConfigureEvent& confEvent) const
{
    // If the incoming event serial is smaller than the serial of a move/resize request we sent previously,
    // then we should ignore the incoming event because it will conflict with the pending request.
    if (confEvent.serial < peer->getMoveResizeSerial())
        return;

    const ScopedValueSetter<bool> scope { peer->inConfigureNotifyHandler, true };

    peer->updateWindowBounds();
    peer->updateBorderSize();
    peer->handleMovedOrResized();
    peer->moveTransientWindows();

    // if the native title bar is dragged, need to tell any active menus, etc.
    if ((peer->getStyleFlags() & ComponentPeer::windowHasTitleBar) != 0)
        dismissBlockingModals (peer);

    auto windowH = (::Window) peer->getNativeHandle();

    if (confEvent.window == windowH && confEvent.above != 0 && isFrontWindow (windowH))
        peer->handleBroughtToFront();
}

void XWindowSystem::handleGravityNotify (X11ComponentPeer* peer) const
{
    peer->updateWindowBounds();
    peer->updateBorderSize();
    peer->handleMovedOrResized();
}

void XWindowSystem::handleReparentNotify (X11ComponentPeer* peer, const XReparentEvent& reparentEvent) const
{
    // A window manager reparents a top-level window into its frame, which doesn't embed the window
    if (peer->getParentWindow() != 0 && reparentEvent.window == peer->getWindowHandle())
        peer->setParentWindow (reparentEvent.parent);

    handleGravityNotify (peer);
}

void XWindowSystem::handleHostWindowMoved (X11ComponentPeer* peer) const
{
    XEvent reparentEvent;

    // The window that moved may be one that the peer has just been moved into, in which case the
    // event that tells the peer about its new parent is still waiting behind this one
    const auto wasReparented = std::invoke ([&]
    {
        XWindowSystemUtilities::ScopedXLock xLock;
        return X11Symbols::getInstance()->xCheckTypedWindowEvent (display, peer->getWindowHandle(), ReparentNotify, &reparentEvent) != 0;
    });

    if (wasReparented)
        handleReparentNotify (peer, reparentEvent.xreparent);

    if (ComponentPeer::isValidPeer (peer))
        peer->hostWindowMoved();
}

bool XWindowSystem::isIconic (Window w) const
{
    jassert (w != 0);

    XWindowSystemUtilities::ScopedXLock xLock;
    XWindowSystemUtilities::GetXProperty prop (display, w, atoms.state, 0, 64, false, atoms.state);

    if (prop.success && prop.actualType == atoms.state
        && prop.actualFormat == 32 && prop.numItems > 0)
    {
        unsigned long state;
        memcpy (&state, prop.data, sizeof (unsigned long));

        return state == IconicState;
    }

    return false;
}

static bool hasWindowStates (::Display* display, ::Window w, Atom windowState, std::initializer_list<Atom> states)
{
    XWindowSystemUtilities::ScopedXLock xLock;
    XWindowSystemUtilities::GetXProperty prop (display, w, windowState, 0, 128, false, XA_ATOM);

    if (! (prop.success && prop.actualFormat == 32 && prop.actualType == XA_ATOM))
        return false;

    const auto* data = unalignedPointerCast<const long*> (prop.data);
    const auto end = data + prop.numItems;

    return std::all_of (states.begin(), states.end(), [&] (auto state)
    {
        return std::find (data, end, (long) state) != end;
    });
}

bool XWindowSystem::isHidden (Window w) const
{
    return hasWindowStates (display, w, atoms.windowState, { atoms.windowStateHidden });
}

bool XWindowSystem::isFullScreen (Window w) const
{
    return hasWindowStates (display, w, atoms.windowState, { atoms.windowStateMaximisedHorz, atoms.windowStateMaximisedVert });
}

bool XWindowSystem::hasFullScreenState (::Window w) const
{
    const auto fullScreen = XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_WM_STATE_FULLSCREEN");
    return fullScreen != None && hasWindowStates (display, w, atoms.windowState, { fullScreen });
}

void XWindowSystem::propertyNotifyEvent (X11ComponentPeer* peer, const XPropertyEvent& event) const
{
    if ((event.atom == atoms.state && isIconic (event.window))
        || (event.atom == atoms.windowState && isHidden (event.window)))
    {
        dismissBlockingModals (peer);
    }

    if (event.atom == XWindowSystemUtilities::Atoms::getIfExists (display, "_NET_FRAME_EXTENTS"))
        peer->updateBorderSize();
}

void XWindowSystem::handleMappingNotify (XMappingEvent& mappingEvent) const
{
    if (mappingEvent.request != MappingPointer)
    {
        // Deal with modifier/keyboard mapping
        XWindowSystemUtilities::ScopedXLock xLock;
        X11Symbols::getInstance()->xRefreshKeyboardMapping (&mappingEvent);
        updateModifierMappings();
    }
}

void XWindowSystem::handleClientMessageEvent (X11ComponentPeer* peer, XClientMessageEvent& clientMsg, XEvent& event) const
{
    if (clientMsg.message_type == atoms.protocols && clientMsg.format == 32)
    {
        auto atom = (Atom) clientMsg.data.l[0];

        if (atom == atoms.protocolList [XWindowSystemUtilities::Atoms::PING])
        {
            auto root = X11Symbols::getInstance()->xRootWindow (display, X11Symbols::getInstance()->xDefaultScreen (display));

            clientMsg.window = root;

            X11Symbols::getInstance()->xSendEvent (display, root, False, NoEventMask, &event);
            X11Symbols::getInstance()->xFlush (display);
        }
        else if (atom == atoms.protocolList [XWindowSystemUtilities::Atoms::TAKE_FOCUS])
        {
            if ((peer->getStyleFlags() & ComponentPeer::windowIgnoresKeyPresses) == 0)
            {
                XWindowAttributes atts;

                XWindowSystemUtilities::ScopedXLock xLock;
                if (clientMsg.window != 0
                     && X11Symbols::getInstance()->xGetWindowAttributes (display, clientMsg.window, &atts))
                {
                    if (atts.map_state == IsViewable)
                    {
                        auto windowH = (::Window) peer->getNativeHandle();

                        X11Symbols::getInstance()->xSetInputFocus (display, (clientMsg.window == windowH ? getFocusWindow (windowH)
                                                                                                         : clientMsg.window),
                                                                   RevertToParent, (::Time) clientMsg.data.l[1]);
                    }
                }
            }
        }
        else if (atom == atoms.protocolList [XWindowSystemUtilities::Atoms::DELETE_WINDOW])
        {
            if (! peer->getComponent().isCurrentlyBlockedByAnotherModalComponent())
                peer->handleUserClosingWindow();
        }
    }
    else if (clientMsg.message_type == atoms.XdndEnter)
    {
        dragAndDropStateMap[peer].handleDragAndDropEnter (clientMsg, peer);
    }
    else if (clientMsg.message_type == atoms.XdndLeave)
    {
        dragAndDropStateMap[peer].handleDragAndDropExit();
    }
    else if (clientMsg.message_type == atoms.XdndPosition)
    {
        dragAndDropStateMap[peer].handleDragAndDropPosition (clientMsg, peer);
    }
    else if (clientMsg.message_type == atoms.XdndDrop)
    {
        dragAndDropStateMap[peer].handleDragAndDropDrop (clientMsg, peer);
    }
    else if (clientMsg.message_type == atoms.XdndStatus)
    {
        dragAndDropStateMap[peer].handleExternalDragAndDropStatus (clientMsg);
    }
    else if (clientMsg.message_type == atoms.XdndFinished)
    {
        dragAndDropStateMap[peer].externalResetDragAndDrop();
    }
    else if (clientMsg.message_type == atoms.XembedMsgType && clientMsg.format == 32)
    {
        handleXEmbedMessage (peer, clientMsg);
    }
}

void XWindowSystem::handleXEmbedMessage (X11ComponentPeer* peer, XClientMessageEvent& clientMsg) const
{
    switch (clientMsg.data.l[1])
    {
        case 0:   // XEMBED_EMBEDDED_NOTIFY
            peer->setParentWindow ((::Window) clientMsg.data.l[3]);
            peer->updateWindowBounds();
            peer->getComponent().setBounds (peer->getBounds());
            break;
        case 4:   // XEMBED_FOCUS_IN
            handleFocusInEvent (peer);
            break;
        case 5:   // XEMBED_FOCUS_OUT
            handleFocusOutEvent (peer);
            break;

        default:
            break;
    }
}


#if JUCE_USE_XINPUT
void XWindowSystem::handleXIDeviceEvent (X11ComponentPeer* peer, int eventType, XIDeviceEvent& deviceEvent) const
{
    const Point eventPos { deviceEvent.event_x, deviceEvent.event_y };

    if ((eventType == XI_ButtonPress || eventType == XI_ButtonRelease)
        && XInputHelpers::scrollTracker.isRedundantButton (deviceEvent))
    {
        return;
    }

    switch (eventType)
    {
        case XI_ButtonPress:
        {
            handleButtonPressEvent (peer,
                                    deviceEvent.mods.effective,
                                    deviceEvent.detail,
                                    deviceEvent.time,
                                    eventPos);
            return;
        }
        case XI_ButtonRelease:
        {
            handleButtonReleaseEvent (peer,
                                      deviceEvent.mods.effective,
                                      deviceEvent.detail,
                                      deviceEvent.time,
                                      eventPos);
            return;
        }
        case XI_Motion:
        {
            // Handling the motion may dispatch later events, so the steps are read first
            const auto steps = XInputHelpers::scrollTracker.getSteps (deviceEvent);

            handleMotionNotifyEvent (peer,
                                     deviceEvent.mods.effective,
                                     deviceEvent.time,
                                     eventPos);

            if (steps.has_value() && ComponentPeer::isValidPeer (peer))
                handleWheelEvent (peer,
                                  getEventTime (deviceEvent.time),
                                  getLogicalMousePos (eventPos, *peer),
                                  (float) steps->x,
                                  (float) steps->y,
                                  steps->isSmooth);

            return;
        }
    }

    const auto touchIndex = XInputHelpers::currentTouches.getIndexOfTouch (peer, deviceEvent.detail);
    const auto touchPos = getLogicalMousePos (eventPos, *peer);
    const auto time = getEventTime (deviceEvent.time);

    const auto touchFlags = eventType == XI_TouchEnd ? 0 : ModifierKeys::leftButtonModifier;
    ModifierKeys::currentModifiers = ModifierKeys::getCurrentModifiers().withoutMouseButtons()
                                                                        .withFlags (touchFlags);
    const auto modsToSend = ModifierKeys::getCurrentModifiers();

    const auto sendTouchEvent = [peer, time, touchIndex] (Point<float> pos, ModifierKeys mods)
    {
        peer->handleMouseEvent (MouseInputSource::InputSourceType::touch,
                                pos,
                                mods,
                                MouseInputSource::defaultPressure,
                                MouseInputSource::defaultOrientation,
                                time,
                                {},
                                touchIndex);

        // In case this component was deleted by the event
        return ComponentPeer::isValidPeer (peer);
    };

    switch (eventType)
    {
        case XI_TouchBegin:
        {
            // This forces a mouse-enter/up event, in case we didn't get one before.
            if (! sendTouchEvent (touchPos, modsToSend.withoutMouseButtons()))
                return;

            break;
        }
        case XI_TouchEnd:
        {
            XInputHelpers::currentTouches.clearTouch (touchIndex);
            break;
        }
    }

    if (! sendTouchEvent (touchPos, modsToSend))
        return;

    if (eventType == XI_TouchEnd)
        sendTouchEvent (MouseInputSource::offscreenMousePos, modsToSend.withoutMouseButtons());
}
#endif

//==============================================================================
void XWindowSystem::dismissBlockingModals (X11ComponentPeer* peer, const XConfigureEvent& configure) const
{
    if (peer == nullptr)
        return;

    const auto peerHandle = peer->getWindowHandle();

    if (configure.window == peerHandle || ! isParentWindowOf (configure.window, peerHandle))
        return;

    // A window manager also configures the frame of a window to restack it, which leaves the
    // window where it was
    if (peer->hasMovedFromLastKnownScreenPosition())
        dismissBlockingModals (peer);
}

void XWindowSystem::windowMessageReceive (XEvent& event)
{
    if (event.xany.window != None)
    {
       #if JUCE_X11_SUPPORTS_XEMBED
        if (! juce_handleXEmbedEvent (nullptr, &event))
       #endif
        {
            auto* instance = getInstance();

            // A client that hosts one of our windows, such as a system tray, forwards a click
            // to it as a synthesised ButtonPress when the pointer is over the host's own surface
            // rather than over the window. Any other pointer event comes from the X server
            // having seen the pointer.
            if (event.xany.send_event)
            {
                if (event.xany.type == ButtonPress)
                    instance->clickForwarded (event.xbutton);
            }
            else if (event.xany.type == ButtonPress || event.xany.type == ButtonRelease
                     || event.xany.type == MotionNotify || event.xany.type == EnterNotify)
            {
                instance->pointerSeenByServer();
            }

            if (auto* xSettings = instance->getXSettings())
            {
                if (event.xany.window == xSettings->getSettingsWindow())
                {
                    if (event.xany.type == PropertyNotify)
                        xSettings->update();
                    else if (event.xany.type == DestroyNotify)
                        instance->initialiseXSettings();

                    return;
                }
            }

           #if JUCE_USE_XINPUT
            if (auto* display = instance->getDisplay();
                const auto xInputOpcode = XInputHelpers::setupXI2 (display))
            {
                // We need to collect and process these mouse events via XInput so that
                // it is possible to detect, and then ignore (via XISlavePointer),
                // emulated mouse events when a touch device is connected.
                switch (event.xany.type)
                {
                    case ButtonPress:
                    case ButtonRelease:
                    case MotionNotify:
                        // Events with send_event set were synthesised by another client, such as GNOME
                        // Shell forwarding a click to a tray icon. They have no XInput counterpart, so
                        // they must be handled here.
                        if (! event.xany.send_event)
                            return;

                        break;
                }

                if (event.xcookie.type == GenericEvent && event.xcookie.extension == xInputOpcode)
                {

                    // You can only call xGetEventData once per event, even if you free the data afterwards
                    if (! X11Symbols::getInstance()->xGetEventData (display, &event.xcookie))
                        return;

                    const ScopeGuard scope { [display, &event] { X11Symbols::getInstance()->xFreeEventData (display, &event.xcookie); }};

                    switch (event.xcookie.evtype)
                    {
                        case XI_Enter:
                        case XI_Leave:
                            // A grab on a master device reports pointer crossings as XInput events
                            // too. The core events for the same crossings are the ones handled.
                            break;

                        case XI_HierarchyChanged:
                            XInputHelpers::touchpads.clear();
                            XInputHelpers::updateScrollAxes (display);
                            break;

                        case XI_DeviceChanged:
                            // A switch to another device doesn't change the axes of either device
                            if (((const XIDeviceChangedEvent*) event.xcookie.data)->reason == XIDeviceChange)
                                XInputHelpers::updateScrollAxes (display);

                            break;

                        case XI_ButtonPress:
                        case XI_ButtonRelease:
                        case XI_Motion:
                        case XI_TouchBegin:
                        case XI_TouchEnd:
                        case XI_TouchUpdate:
                            if (auto* deviceEvent = (XIDeviceEvent*) event.xcookie.data;
                                auto* peer = dynamic_cast<X11ComponentPeer*> (getPeerFor (deviceEvent->event)))
                            {
                                LinuxInputState::get().inputReceived (peer->getComponent());
                                instance->handleXIDeviceEvent (peer, event.xcookie.evtype, *deviceEvent);
                            }

                            break;

                        default:
                            // Unhandled event type
                            jassertfalse;
                            break;
                    }

                    return;
                }
            }
           #endif

            if (auto* peer = dynamic_cast<X11ComponentPeer*> (getPeerFor (event.xany.window)))
            {
                instance->handleWindowMessage (peer, event);
                return;
            }

            if (event.type == ConfigureNotify && event.xconfigure.window == X11Symbols::getInstance()->xDefaultRootWindow (instance->display))
            {
                // Xlib's copy of the screen's size isn't updated when the screen is resized
                instance->screenWidth = event.xconfigure.width;
                return;
            }

            if (event.type == PropertyNotify && instance->updateWorkAreas (event.xproperty.atom))
                NullCheckedInvocation::invoke (instance->displaysChangedCallback);

            if (event.type != ConfigureNotify)
                return;

            for (auto i = ComponentPeer::getNumPeers(); --i >= 0;)
                instance->dismissBlockingModals (dynamic_cast<X11ComponentPeer*> (ComponentPeer::getPeer (i)),
                                                 event.xconfigure);

            // Moving a window runs application code, which may close windows
            for (auto i = ComponentPeer::getNumPeers(); --i >= 0;)
                if (i < ComponentPeer::getNumPeers())
                    if (auto* peer = dynamic_cast<X11ComponentPeer*> (ComponentPeer::getPeer (i)))
                        if (peer->getParentWindow() != 0 && instance->isParentWindowOf (event.xconfigure.window, peer->getWindowHandle()))
                            instance->handleHostWindowMoved (peer);
        }
    }
    else if (event.xany.type == KeymapNotify)
    {
        auto& keymapEvent = (const XKeymapEvent&) event.xkeymap;
        memcpy (Keys::keyStates, keymapEvent.key_vector, 32);
    }
}

//==============================================================================
Image createSnapshotOfNativeWindow (void* window)
{
    ::Window root;
    int wx, wy;
    unsigned int ww, wh, bw, bitDepth;

    XWindowSystemUtilities::ScopedXLock xLock;

    const auto display = XWindowSystem::getInstance()->getDisplay();

    if (! X11Symbols::getInstance()->xGetGeometry (display, (::Drawable) window, &root, &wx, &wy, &ww, &wh, &bw, &bitDepth))
        return {};

    const auto scale = std::invoke ([]
    {
        if (const auto displayScale = XWindowSystem::getInstance()->getXwaylandDisplayScale())
            return *displayScale;

        if (auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay())
            return d->scale;

        return 1.0;
    });

    auto image = Image { new XBitmapImage { X11Symbols::getInstance()->xGetImage (display,
                                                                                  (::Drawable) window,
                                                                                  0,
                                                                                  0,
                                                                                  ww,
                                                                                  wh,
                                                                                  AllPlanes,
                                                                                  ZPixmap) } };
    return image.rescaled ((int) ((double) ww / scale), (int) ((double) wh / scale));
}

//==============================================================================
#if JUCE_UNIT_TESTS

class XwaylandScaleTests final : public UnitTest
{
public:
    XwaylandScaleTests()
        : UnitTest ("XwaylandScale", UnitTestCategories::gui) {}

    void runTest() override
    {
        const auto makeDisplays = [] (std::initializer_list<Rectangle<float>> logicalBounds)
        {
            Array<Displays::Display> displays;

            for (const auto& bounds : logicalBounds)
            {
                Displays::Display d;
                d.logicalBounds = bounds;
                displays.add (d);
            }

            return displays;
        };

        // A screen of 1920 pixels for a layout of 960 logical pixels, as Mutter has for a display
        // of 1280 pixels at 133%
        constexpr auto screenWidth = 1920;
        constexpr auto layoutWidth = 960.0f;
        constexpr auto height = 600.0f;

        testCase ("The scale is the ratio of the X server's screen to the compositor's layout", [&]
        {
            const auto displays = makeDisplays ({ { layoutWidth, height } });

            expect (calculateXwaylandScale (displays, 1.0f, screenWidth) == 2.0);
            expect (calculateXwaylandScale (displays, 1.0f, screenWidth / 2) == 1.0);
            expect (calculateXwaylandScale (displays, 1.0f, screenWidth * 3 / 4) == 1.5);
        });

        testCase ("The desktop's global scale doesn't change the scale", [&]
        {
            const auto displays = makeDisplays ({ { layoutWidth / 2.0f, height / 2.0f } });

            expect (calculateXwaylandScale (displays, 2.0f, screenWidth) == 2.0);
        });

        testCase ("The layout ends at the far edge of the last display", [&]
        {
            const auto half = layoutWidth / 2.0f;

            expect (calculateXwaylandScale (makeDisplays ({ { half, height }, { half, 0.0f, half, height } }), 1.0f, screenWidth) == 2.0);
            expect (calculateXwaylandScale (makeDisplays ({ { half, 0.0f, half, height } }), 1.0f, screenWidth) == 2.0);
        });

        testCase ("A logical size that the compositor has rounded gives the scale it was rounded from", [&]
        {
            expect (calculateXwaylandScale (makeDisplays ({ { 1707.0f, 960.0f } }), 1.0f, 2560) == 1.5);
            expect (calculateXwaylandScale (makeDisplays ({ { 2194.0f, 1234.0f } }), 1.0f, 3840) == 1.75);
        });

        testCase ("No scale is found when there is no screen or layout to compare", [&]
        {
            expect (calculateXwaylandScale ({}, 1.0f, screenWidth) == std::nullopt);
            expect (calculateXwaylandScale (makeDisplays ({ { layoutWidth, height } }), 1.0f, 0) == std::nullopt);
        });

        testCase ("A screen that is narrower than the layout has a scale of 1", [&]
        {
            expect (calculateXwaylandScale (makeDisplays ({ { layoutWidth, height } }), 1.0f, screenWidth / 4) == 1.0);
        });
    }
};

static XwaylandScaleTests xwaylandScaleTests;

#endif

//==============================================================================
#if JUCE_UNIT_TESTS && JUCE_USE_XINPUT

class XInputScrollTrackerTests final : public UnitTest
{
public:
    static constexpr auto serial = 100ul;

    XInputScrollTrackerTests()
        : UnitTest ("XInputScrollTracker", UnitTestCategories::gui) {}

    void runTest() override
    {
        constexpr auto mouse = 10, touchpad = 11, reversed = 12, unknown = 13;
        constexpr auto horizontal = 2, vertical = 3, tilt = 4;

        const auto makeTracker = [&]
        {
            XInputHelpers::ScrollTracker tracker;
            tracker.setAxes ({ { mouse,    horizontal, false, false,  120.0, 1200.0 },
                               { mouse,    vertical,   true,  false,  120.0, 2400.0 },
                               { mouse,    tilt,       false, false,  120.0, 0.0 },
                               { touchpad, vertical,   true,  true,   15.0,  0.0 },
                               { reversed, vertical,   true,  false, -1.0,   0.0 } },
                             serial);
            return tracker;
        };

        const auto getSteps = [] (auto& tracker, int device, std::map<int, double> valuators, unsigned long eventSerial = serial, ::Time time = 0)
        {
            unsigned char mask[1]{};
            std::vector<double> values;

            for (const auto& [valuator, value] : valuators)
            {
                XISetMask (mask, valuator);
                values.push_back (value);
            }

            XIDeviceEvent event{};
            event.serial = eventSerial;
            event.time = time;
            event.sourceid = device;
            event.valuators = { (int) std::size (mask), mask, values.data() };
            return tracker.getSteps (event);
        };

        const auto expectSteps = [&] (const std::optional<XInputHelpers::ScrollSteps>& steps, double x, double y, bool isSmooth)
        {
            expect (steps.has_value());

            if (! steps.has_value())
                return;

            expectWithinAbsoluteError (steps->x, x, 1.0e-6);
            expectWithinAbsoluteError (steps->y, y, 1.0e-6);
            expect (steps->isSmooth == isSmooth);
        };

        testCase ("Whole steps are positive upwards and to the left", [&]
        {
            auto tracker = makeTracker();
            expectSteps (getSteps (tracker, mouse, { { vertical, 2520.0 } }), 0.0, -1.0, false);
            expectSteps (getSteps (tracker, mouse, { { vertical, 2280.0 } }), 0.0, 2.0, false);
            expectSteps (getSteps (tracker, mouse, { { horizontal, 1320.0 } }), -1.0, 0.0, false);
        });

        testCase ("Valuators with the same orientation are added together", [&]
        {
            auto tracker = makeTracker();
            expectSteps (getSteps (tracker, mouse, { { horizontal, 1320.0 }, { tilt, 240.0 } }), -3.0, 0.0, false);
        });

        testCase ("The position of the pointer is skipped when reading the scroll valuators", [&]
        {
            auto tracker = makeTracker();
            expectSteps (getSteps (tracker, mouse, { { 0, 50.0 }, { 1, 60.0 }, { horizontal, 1080.0 }, { vertical, 2640.0 } }), 1.0, -2.0, false);
            expect (! getSteps (tracker, mouse, { { 0, 51.0 }, { 1, 61.0 } }).has_value());
        });

        testCase ("Parts of a step and touchpads are smooth", [&]
        {
            auto tracker = makeTracker();
            expectSteps (getSteps (tracker, mouse, { { vertical, 2430.0 } }), 0.0, -0.25, true);
            expectSteps (getSteps (tracker, touchpad, { { vertical, 15.0 } }), 0.0, -1.0, true);
        });

        testCase ("A negative increment reverses the direction", [&]
        {
            auto tracker = makeTracker();
            expectSteps (getSteps (tracker, reversed, { { vertical, 1.0 } }), 0.0, 1.0, false);
        });

        testCase ("Events from before the totals were read and from other devices are ignored", [&]
        {
            auto tracker = makeTracker();
            expect (! getSteps (tracker, mouse, { { vertical, 2280.0 } }, serial - 1).has_value());
            expect (! getSteps (tracker, unknown, { { vertical, 2280.0 } }).has_value());
            expectSteps (getSteps (tracker, mouse, { { vertical, 2520.0 } }), 0.0, -1.0, false);
        });

        testCase ("Only the buttons that belong to a counted event are redundant", [&]
        {
            auto tracker = makeTracker();

            const auto isRedundant = [&] (int device, ::Time time, int button = 4)
            {
                XIDeviceEvent event{};
                event.time = time;
                event.sourceid = device;
                event.detail = button;
                return tracker.isRedundantButton (event);
            };

            expect (! isRedundant (mouse, 0));

            getSteps (tracker, mouse, { { vertical, 2280.0 } }, serial - 1, 1);
            expect (! isRedundant (mouse, 1));

            getSteps (tracker, mouse, { { vertical, 2520.0 } }, serial, 2);
            expect (isRedundant (mouse, 2));
            expect (! isRedundant (mouse, 2, 1));
            expect (! isRedundant (mouse, 3));
            expect (! isRedundant (touchpad, 2));

            tracker.setAxes ({}, serial + 1);
            expect (isRedundant (mouse, 2));

            // Another step can arrive within the same millisecond
            getSteps (tracker, mouse, { { vertical, 2640.0 } }, serial, 2);
            expect (! isRedundant (mouse, 2));
        });
    }
};

static XInputScrollTrackerTests xInputScrollTrackerTests;

#endif

} // namespace juce
