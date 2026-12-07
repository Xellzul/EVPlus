/* burgerkbwin.cpp -- BurgerLib's keyboard and mouse (InKeyboard, InKeyboardWin95, InMouseWin95) on SDL's
   events: the event pump, the key queue, the held keys, the mouse buttons and position. */

#include <SDL3/SDL.h>
#include "burger.h"
#include "keypress.h"
#include "platform.h"
#include "screen.h"

/* port/dialogmgr.cpp: the window's own events */
extern void WinGameActivate(int on);
extern void WinGameMinimized(void);
extern void WinGameWindowMode(int windowed);
extern void WinGameClose(void);
extern void WinGameInputSeen(void);

#define kKeyQueueSize   256                     /* entries; one stays free */
#define kKeyQueueMask   (kKeyQueueSize - 1)

static int32_t BurgerKeyStart;                   /* 0x008658a4 */
static int32_t BurgerKeyEnd;                     /* 0x008658a8 */
static KeyPress BurgerKeyBuffer[kKeyQueueSize];  /* key presses and typed characters */
static bool KeyTextMayFollow;                    /* this poll batch's last entry: a Key entry, its text to follow */
static Word Recurse;                             /* 0x00865aac */
static Word32 Win95MouseButton;                  /* 0x008701a0 */
static int32_t Win95MouseX;                      /* 0x0087001c */
static int32_t Win95MouseY;                      /* 0x00870020 */
static int32_t WheelNotches;                     /* whole wheel notches not taken yet; > 0 = up */
int32_t MouseClicked;                            /* 0x0087017c */

#define kWheelBacklog   3                /* wheel notches kept for later dialog passes */
#define kMouseButtons   (SDL_BUTTON_LMASK | SDL_BUTTON_MMASK | SDL_BUTTON_RMASK)   /* the side buttons are not used */

/* keypress.h's Key values are SDL's key codes */
static_assert((int32_t)Key::Return == SDLK_RETURN && (int32_t)Key::Delete == SDLK_DELETE, "Key");
static_assert((int32_t)Key::CapsLock == SDLK_CAPSLOCK && (int32_t)Key::F12 == SDLK_F12, "Key");
static_assert((int32_t)Key::PrintScreen == SDLK_PRINTSCREEN && (int32_t)Key::Pause == SDLK_PAUSE, "Key");
static_assert((int32_t)Key::Insert == SDLK_INSERT && (int32_t)Key::PageDown == SDLK_PAGEDOWN, "Key");
static_assert((int32_t)Key::Up == SDLK_UP && (int32_t)Key::KpEnter == SDLK_KP_ENTER, "Key");
static_assert((int32_t)Key::Kp9 == SDLK_KP_9 && (int32_t)Key::Kp0 == SDLK_KP_0, "Key");
static_assert((int32_t)Key::KpPeriod == SDLK_KP_PERIOD && (int32_t)Key::KpEquals == SDLK_KP_EQUALS, "Key");
static_assert((int32_t)Key::KpComma == SDLK_KP_COMMA && (int32_t)Key::RGui == SDLK_RGUI, "Key");
static_assert((int32_t)Key::Mode == SDLK_MODE && (int32_t)Key::Z == SDLK_Z, "Key");
static_assert((int32_t)Key::Backspace == SDLK_BACKSPACE && (int32_t)Key::Tab == SDLK_TAB, "Key");
static_assert((int32_t)Key::Escape == SDLK_ESCAPE && (int32_t)Key::Space == SDLK_SPACE, "Key");
static_assert((int32_t)Key::Quote == SDLK_APOSTROPHE && (int32_t)Key::Comma == SDLK_COMMA, "Key");
static_assert((int32_t)Key::Minus == SDLK_MINUS && (int32_t)Key::Period == SDLK_PERIOD, "Key");
static_assert((int32_t)Key::Slash == SDLK_SLASH && (int32_t)Key::Semicolon == SDLK_SEMICOLON, "Key");
static_assert((int32_t)Key::Equals == SDLK_EQUALS && (int32_t)Key::Plus == SDLK_PLUS, "Key");
static_assert((int32_t)Key::LeftBracket == SDLK_LEFTBRACKET && (int32_t)Key::Backslash == SDLK_BACKSLASH, "Key");
static_assert((int32_t)Key::RightBracket == SDLK_RIGHTBRACKET && (int32_t)Key::Grave == SDLK_GRAVE, "Key");
static_assert((int32_t)Key::Digit0 == SDLK_0 && (int32_t)Key::Digit9 == SDLK_9, "Key");
static_assert((int32_t)Key::A == SDLK_A && (int32_t)Key::M == SDLK_M, "Key");
static_assert((int32_t)Key::F1 == SDLK_F1 && (int32_t)Key::F6 == SDLK_F6, "Key");
static_assert((int32_t)Key::ScrollLock == SDLK_SCROLLLOCK && (int32_t)Key::Home == SDLK_HOME, "Key");
static_assert((int32_t)Key::PageUp == SDLK_PAGEUP && (int32_t)Key::End == SDLK_END, "Key");
static_assert((int32_t)Key::Right == SDLK_RIGHT && (int32_t)Key::Left == SDLK_LEFT, "Key");
static_assert((int32_t)Key::Down == SDLK_DOWN && (int32_t)Key::NumLock == SDLK_NUMLOCKCLEAR, "Key");
static_assert((int32_t)Key::KpDivide == SDLK_KP_DIVIDE && (int32_t)Key::KpMultiply == SDLK_KP_MULTIPLY, "Key");
static_assert((int32_t)Key::KpMinus == SDLK_KP_MINUS && (int32_t)Key::KpPlus == SDLK_KP_PLUS, "Key");
static_assert((int32_t)Key::Kp1 == SDLK_KP_1 && (int32_t)Key::Kp5 == SDLK_KP_5, "Key");
static_assert((int32_t)Key::LCtrl == SDLK_LCTRL && (int32_t)Key::LShift == SDLK_LSHIFT, "Key");
static_assert((int32_t)Key::LAlt == SDLK_LALT && (int32_t)Key::LGui == SDLK_LGUI, "Key");
static_assert((int32_t)Key::RCtrl == SDLK_RCTRL && (int32_t)Key::RShift == SDLK_RSHIFT, "Key");
static_assert((int32_t)Key::RAlt == SDLK_RALT, "Key");

/* Queue one entry; a full queue drops it. False when dropped. */
static bool BurgerPostKey(const KeyPress &press)
{
    int32_t end;
    int32_t next;

    end = BurgerKeyEnd;
    next = (end + 1) & kKeyQueueMask;
    if (next == BurgerKeyStart)
        return false;
    BurgerKeyBuffer[end] = press;
    BurgerKeyEnd = next;
    return true;
}

/* The keypad's digits act as the navigation keys: Num Lock off. A Mac keypad has no Num Lock and always types
   digits (SDL never reports Num Lock there). */
static bool KeypadNavigates(SDL_Keymod mod)
{
#ifdef SDL_PLATFORM_MACOS
    (void)mod;
    return false;
#else
    return (mod & SDL_KMOD_NUM) == 0;
#endif
}

/* The character a key press types by the layout, 0 for none: the layout's character with Shift, Caps Lock and
   AltGr (Option on macOS, also Ctrl+Alt on Windows). ASCII only: the fields take ASCII text. */
static int KeyChar(SDL_Scancode code, SDL_Keycode key, SDL_Keymod mod)
{
    SDL_Keymod lookup;
    bool altGr;
    bool upper;

#ifdef SDL_PLATFORM_WIN32
    /* Windows reports AltGr as Right Alt alone and types its characters with Ctrl+Alt too */
    altGr = (mod & SDL_KMOD_RALT) != 0 || ((mod & SDL_KMOD_CTRL) != 0 && (mod & SDL_KMOD_ALT) != 0);
#else
    altGr = false;
#endif
    if ((mod & SDL_KMOD_GUI) != 0 || ((mod & SDL_KMOD_CTRL) != 0 && !altGr))
        return 0;
#ifndef SDL_PLATFORM_MACOS
    if ((mod & SDL_KMOD_LALT) != 0 && (mod & SDL_KMOD_CTRL) == 0)
        return 0;
#endif
    if ((mod & SDL_KMOD_CTRL) == 0) {
        switch (code) {
        case SDL_SCANCODE_KP_PLUS:      return '+';
        case SDL_SCANCODE_KP_MINUS:     return '-';
        case SDL_SCANCODE_KP_MULTIPLY:  return '*';
        case SDL_SCANCODE_KP_DIVIDE:    return '/';
        case SDL_SCANCODE_KP_EQUALS:    return '=';
        case SDL_SCANCODE_KP_COMMA:     return ',';
        default:                        break;
        }
        if ((code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_0) || code == SDL_SCANCODE_KP_PERIOD) {
            if (KeypadNavigates(mod))
                return 0;
            if (code == SDL_SCANCODE_KP_PERIOD)
                return '.';
            return code == SDL_SCANCODE_KP_0 ? '0' : '1' + (code - SDL_SCANCODE_KP_1);
        }
    }
    if (key >= 'a' && key <= 'z' && (mod & (SDL_KMOD_MODE | SDL_KMOD_RALT | SDL_KMOD_ALT)) == 0) {
#ifdef SDL_PLATFORM_MACOS
        /* Caps Lock gives upper case with Shift too */
        upper = (mod & (SDL_KMOD_SHIFT | SDL_KMOD_CAPS)) != 0;
#else
        upper = ((mod & SDL_KMOD_SHIFT) != 0) != ((mod & SDL_KMOD_CAPS) != 0);
#endif
        return upper ? (int)(key - 'a' + 'A') : (int)key;
    }
    lookup = (SDL_Keymod)(mod & (SDL_KMOD_SHIFT | SDL_KMOD_CAPS | SDL_KMOD_MODE));
    if (altGr)
        lookup = (SDL_Keymod)(lookup | SDL_KMOD_MODE);
#ifdef SDL_PLATFORM_MACOS
    lookup = (SDL_Keymod)(lookup | (mod & SDL_KMOD_ALT));
#endif
    key = SDL_GetKeyFromScancode(code, lookup, false);
    if (key < 0x20 || key > 0x7e)
        return 0;
    return (int)key;
}

/* The key of a key press: SDL's key code; the keypad's digits and period are the navigation keys while
   KeypadNavigates. */
static Key KeyFromEvent(SDL_Scancode code, SDL_Keycode key, SDL_Keymod mod)
{
    if (KeypadNavigates(mod)) {
        switch (code) {
        case SDL_SCANCODE_KP_7:         return Key::Home;
        case SDL_SCANCODE_KP_8:         return Key::Up;
        case SDL_SCANCODE_KP_9:         return Key::PageUp;
        case SDL_SCANCODE_KP_4:         return Key::Left;
        case SDL_SCANCODE_KP_6:         return Key::Right;
        case SDL_SCANCODE_KP_1:         return Key::End;
        case SDL_SCANCODE_KP_2:         return Key::Down;
        case SDL_SCANCODE_KP_3:         return Key::PageDown;
        case SDL_SCANCODE_KP_0:         return Key::Insert;
        case SDL_SCANCODE_KP_PERIOD:    return Key::Delete;
        default:                        break;
        }
    }
    return (Key)key;
}

/* SDL's modifier state as KeyMod bits */
static uint8_t KeyModsOf(SDL_Keymod mod)
{
    uint8_t mods = 0;

    if ((mod & SDL_KMOD_SHIFT) != 0)
        mods |= kModShift;
    if ((mod & SDL_KMOD_CTRL) != 0)
        mods |= kModCtrl;
    if ((mod & SDL_KMOD_ALT) != 0)
        mods |= kModAlt;
    if ((mod & SDL_KMOD_GUI) != 0)
        mods |= kModGui;
    return mods;
}

/* Pop the next entry; false when the queue is empty. Takes the waiting events first. */
bool KeyboardTake(KeyPress *out)
{
    int32_t i;

    ProcessSystemEvents();
    i = BurgerKeyStart;
    if (i == BurgerKeyEnd)
        return false;
    BurgerKeyStart = (i + 1) & kKeyQueueMask;
    *out = BurgerKeyBuffer[i];
    return true;
}

/* Drop the next entry when it is the text of the key press taken just before: followsKey and the character the
   key types. Other text, such as an input method's text committed by that key, stays. */
void KeyboardDropKeyText(const KeyPress &key)
{
    int32_t i;

    i = BurgerKeyStart;
    if (i != BurgerKeyEnd && BurgerKeyBuffer[i].kind == PressKind::Text && BurgerKeyBuffer[i].followsKey
            && key.ch != 0 && BurgerKeyBuffer[i].text == key.ch)
        BurgerKeyStart = (i + 1) & kKeyQueueMask;
}

/* Take the waiting events into the key queue. */
void KeyboardPump(void)
{
    ProcessSystemEvents();
}

/* KeyIsDown (BurgerLib KeyboardIsPressed). */
// FUNCTION: EVNOVA 0x004f1900
unsigned int KeyIsDown(ScanCode scanCode)
{
    if ((unsigned)scanCode >= kScanCount)
        return 0;
    return PlatKeyIsDown((int)scanCode);
}

/* Any key held but Caps, Num and Scroll Lock. */
bool AnyKeyIsDown(void)
{
    return PlatAnyKeyDown() != 0;
}

/* Take the waiting events, empty the key queue and forget every click. */
/* KeyboardFlush (BurgerLib KeyboardFlush). */
void KeyboardFlush(void)
{
    ProcessSystemEvents();
    BurgerKeyStart = BurgerKeyEnd;
    KeyTextMayFollow = false;
    MouseClicked = 0;
}

/* MouseReadButtons (BurgerLib InMouseWin95). */
// FUNCTION: EVNOVA 0x004d7b10
int MouseReadButtons(void)
{
    return Win95MouseButton;
}

/* Both axes are clamped to [0, extent-1]; a negative reads as 0. */
/* MouseReadPosition (BurgerLib MouseReadAbs). */
// FUNCTION: EVNOVA 0x004d7b20
void MouseReadPosition(int32_t *h, int32_t *v)
{
    int32_t p;

    if (h != 0) {
        p = Win95MouseX;
        if (p < 0)
            p = 0;
        if (p >= Screen::Get().width)
            p = Screen::Get().width - 1;
        *h = p;
    }
    if (v != 0) {
        p = Win95MouseY;
        if (p < 0)
            p = 0;
        if (p >= Screen::Get().height)
            p = Screen::Get().height - 1;
        *v = p;
    }
}

/* Take one wheel notch: 1 up, -1 down, 0 none. */
int MouseTakeWheel(void)
{
    if (WheelNotches > 0) {
        WheelNotches--;
        return 1;
    }
    if (WheelNotches < 0) {
        WheelNotches++;
        return -1;
    }
    return 0;
}

/* Forget the wheel notches not taken. */
void MouseFlushWheel(void)
{
    WheelNotches = 0;
}

/* Win95ProcessMessage (BurgerLib InKeyboardWin95, 0x004d7330) and the window procedure's part
   (WinGameWndProc, port/dialogmgr.cpp), on an SDL event in place of a Win32 message. */
static void Win95ProcessEvent(const SDL_Event *e)
{
    const char *text;
    Uint32 ch;
    KeyPress press;

    switch (e->type) {
    case SDL_EVENT_KEY_DOWN:
        press.key = KeyFromEvent(e->key.scancode, e->key.key, e->key.mod);
        /* an ISO keyboard's key left of Enter is Backslash, as KeyIsDown has it */
        press.scan = ScanCode(e->key.scancode == SDL_SCANCODE_NONUSHASH ? SDL_SCANCODE_BACKSLASH : e->key.scancode);
        press.mods = KeyModsOf(e->key.mod);
        press.repeat = e->key.repeat;
        press.typed = !PlatTextInputOn();
        press.ch = (uint32_t)KeyChar(e->key.scancode, e->key.key, e->key.mod);
        KeyTextMayFollow = BurgerPostKey(press) && press.ch != 0 && !press.typed;
        break;
    case SDL_EVENT_TEXT_INPUT:
        if (!PlatTextInputOn())
            return;                 /* typed characters came with their key presses */
        text = e->text.text;
        press.kind = PressKind::Text;
        while ((ch = SDL_StepUTF8(&text, NULL)) != 0) {
            press.followsKey = KeyTextMayFollow;
            press.text = ch;
            BurgerPostKey(press);
            KeyTextMayFollow = false;
        }
        return;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        Win95MouseButton |= SDL_BUTTON_MASK(e->button.button) & kMouseButtons;
        MouseClicked |= SDL_BUTTON_MASK(e->button.button) & kMouseButtons;
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        Win95MouseButton &= ~SDL_BUTTON_MASK(e->button.button);
        break;
    case SDL_EVENT_MOUSE_MOTION:
        Win95MouseX = (int32_t)SDL_floorf(e->motion.x);
        Win95MouseY = (int32_t)SDL_floorf(e->motion.y);
        break;
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
        WinGameActivate(1);
        break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        WinGameActivate(0);
        break;
    case SDL_EVENT_WINDOW_MINIMIZED:
        WinGameMinimized();
        break;
    case SDL_EVENT_WINDOW_ENTER_FULLSCREEN:
        WinGameWindowMode(0);
        break;
    case SDL_EVENT_WINDOW_LEAVE_FULLSCREEN:
        WinGameWindowMode(1);
        break;
    case SDL_EVENT_QUIT:
        WinGameClose();
        return;
    case SDL_EVENT_RENDER_TARGETS_RESET:
    case SDL_EVENT_RENDER_DEVICE_RESET:
    case SDL_EVENT_RENDER_DEVICE_LOST:
        PlatDebugLog(e->type == SDL_EVENT_RENDER_TARGETS_RESET ? "render targets lost"
                     : e->type == SDL_EVENT_RENDER_DEVICE_RESET ? "render device reset" : "render device lost");
        Fatal("The graphics device was reset (SDL's %s renderer).", PlatRendererName());
        return;
    case SDL_EVENT_MOUSE_WHEEL:
        /* integer_y: SDL's whole notches, trackpad fractions summed, in the system's scroll direction; a few
           kept at most, so a flicked wheel does not keep scrolling after it stops */
        WheelNotches += e->wheel.integer_y;
        if (WheelNotches > kWheelBacklog)
            WheelNotches = kWheelBacklog;
        if (WheelNotches < -kWheelBacklog)
            WheelNotches = -kWheelBacklog;
        break;
    case SDL_EVENT_KEY_UP:
        break;
    default:
        return;
    }
    WinGameInputSeen();
}

/* ProcessSystemEvents (BurgerLib InKeyboardWin95). */
// FUNCTION: EVNOVA 0x004d79a0
void ProcessSystemEvents(void)
{
    SDL_Event e;

    if (Recurse == 0) {
        Recurse = 1;
        KeyTextMayFollow = false;
        while (PlatPollEvent(&e) != 0)
            Win95ProcessEvent(&e);
        Recurse = 0;
    }
}

/* Reset the input subsystem: empty the key queue, forget every click. */
/* KeyboardInit (BurgerLib KeyboardInit). */
// FUNCTION: EVNOVA 0x004d7a80
void KeyboardInit(void)
{
    BurgerKeyStart = 0;
    BurgerKeyEnd = 0;
    KeyTextMayFollow = false;
    MouseClicked = 0;
}
