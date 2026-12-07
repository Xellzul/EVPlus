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

/* The key character a key gives of its own rather than a typed one, -1 for the other keys. Shift, Ctrl and Alt
   give 0: they reach a dialog as a key press, so a binding on Shift, Ctrl, Alt or an F key works in the dialogs
   that check the bindings on a key press. The keypad's keys are the navigation keys
   while KeypadNavigates. */
static int SpecialKey(SDL_Scancode code, SDL_Keymod mod)
{
    if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12)
        return kF1Char + (code - SDL_SCANCODE_F1);
    if (KeypadNavigates(mod)) {
        switch (code) {
        case SDL_SCANCODE_KP_7:         code = SDL_SCANCODE_HOME; break;
        case SDL_SCANCODE_KP_8:         code = SDL_SCANCODE_UP; break;
        case SDL_SCANCODE_KP_9:         code = SDL_SCANCODE_PAGEUP; break;
        case SDL_SCANCODE_KP_4:         code = SDL_SCANCODE_LEFT; break;
        case SDL_SCANCODE_KP_6:         code = SDL_SCANCODE_RIGHT; break;
        case SDL_SCANCODE_KP_1:         code = SDL_SCANCODE_END; break;
        case SDL_SCANCODE_KP_2:         code = SDL_SCANCODE_DOWN; break;
        case SDL_SCANCODE_KP_3:         code = SDL_SCANCODE_PAGEDOWN; break;
        case SDL_SCANCODE_KP_0:         code = SDL_SCANCODE_INSERT; break;
        case SDL_SCANCODE_KP_PERIOD:    code = SDL_SCANCODE_DELETE; break;
        default:                        break;
        }
    }
    switch (code) {
    case SDL_SCANCODE_HOME:         return kHomeChar;
    case SDL_SCANCODE_UP:           return kUpArrowChar;
    case SDL_SCANCODE_PAGEUP:       return kPageUpChar;
    case SDL_SCANCODE_LEFT:         return kLeftArrowChar;
    case SDL_SCANCODE_RIGHT:        return kRightArrowChar;
    case SDL_SCANCODE_END:          return kEndChar;
    case SDL_SCANCODE_DOWN:         return kDownArrowChar;
    case SDL_SCANCODE_PAGEDOWN:     return kPageDownChar;
    case SDL_SCANCODE_INSERT:       return kInsertChar;
    case SDL_SCANCODE_DELETE:       return kDeleteChar;
    case SDL_SCANCODE_PAUSE:        return kPauseChar;
    case SDL_SCANCODE_SCROLLLOCK:   return kScrollLockChar;
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_RCTRL:
    case SDL_SCANCODE_LSHIFT:
    case SDL_SCANCODE_RSHIFT:
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT:         return 0;
    default:                        return -1;
    }
}

/* The characters a key press types that SDL's text input leaves out: it reports printable text only. */
static int ControlChar(SDL_Scancode code, SDL_Keymod mod)
{
    SDL_Keycode key;

    switch (code) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:     return kReturnChar;
    case SDL_SCANCODE_BACKSPACE:    return kBackspaceChar;
    case SDL_SCANCODE_TAB:          return kTabChar;
    case SDL_SCANCODE_ESCAPE:       return kEscapeChar;
    default:                        break;
    }
    if ((mod & SDL_KMOD_CTRL) != 0 && (mod & SDL_KMOD_ALT) == 0) {
        key = SDL_GetKeyFromScancode(code, SDL_KMOD_NONE, false);
        if (key >= 'a' && key <= 'z')
            return (int)(key - 'a' + 1);
    }
#ifdef SDL_PLATFORM_WIN32
    /* Alt+key: Windows types the key's character (WM_SYSCHAR), which SDL does not pass on. Left Alt
       only, without Ctrl: Right Alt and Ctrl+Alt are AltGr, typed by KeyChar or as text. */
    if ((mod & SDL_KMOD_LALT) != 0 && (mod & (SDL_KMOD_RALT | SDL_KMOD_CTRL | SDL_KMOD_GUI)) == 0) {
        key = SDL_GetKeyFromScancode(code, (SDL_Keymod)(mod & (SDL_KMOD_SHIFT | SDL_KMOD_CAPS)), false);
        if (key >= 0x20 && key < 0x7f)
            return (int)key;
    }
#endif
    return 0;
}

/* The character a key press types by the layout, 0 for none: the layout's character with Shift, Caps Lock and
   AltGr (Option on macOS, also Ctrl+Alt on Windows). ASCII only: a higher code would act as one of the key codes
   of SpecialKey. */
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

/* code page 1252's 0x80..0x9f, the characters that are not their own Unicode code point */
static const Word16 Ansi80[32] = {
    0x20ac, 0, 0x201a, 0x0192, 0x201e, 0x2026, 0x2020, 0x2021, 0x02c6, 0x2030, 0x0160, 0x2039, 0x0152, 0, 0x017d, 0,
    0, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022, 0x2013, 0x2014, 0x02dc, 0x2122, 0x0161, 0x203a, 0x0153, 0, 0x017e, 0x0178
};

/* A typed character as the byte the game's Win32 window received in its WM_CHAR: the Western ANSI code
   page, 1252. 0 for a character it does not have. */
static Word AnsiChar(Uint32 ch)
{
    Word i;

    if (ch < 0x80 || (ch >= 0xa0 && ch <= 0xff))
        return ch;
    for (i = 0; i < 32; i++) {
        if (Ansi80[i] == ch)
            return 0x80 + i;
    }
    return 0;
}

/* The key character the byte readers give for a key press, -1 for none: SpecialKey's code, else ControlChar's
   character, else the typed character while text input is off. */
static int KeyByte(const SDL_Event *e, const KeyPress &press)
{
    int key;

    key = SpecialKey(e->key.scancode, e->key.mod);
    if (key >= 0)
        return key;
    key = AnsiChar(ControlChar(e->key.scancode, e->key.mod));
    if (key != 0)
        return key;
    if (press.typed && press.ch != 0)
        return (int)press.ch;
    return -1;
}

/* Drop the entries at the head of the queue that give the byte readers no key character. */
static void SkipBytelessKeys(void)
{
    while (BurgerKeyStart != BurgerKeyEnd && BurgerKeyBuffer[BurgerKeyStart].byte < 0)
        BurgerKeyStart = (BurgerKeyStart + 1) & kKeyQueueMask;
}

/* KeyboardGetch (BurgerLib InKeyboardWin95). */
unsigned int KeyboardGetch(void)
{
    int32_t i;

    SkipBytelessKeys();
    if (BurgerKeyStart == BurgerKeyEnd) {
        while (KeyboardKbhit() == 0)
            ;
        SkipBytelessKeys();
    }
    i = BurgerKeyStart;
    BurgerKeyStart = (i + 1) & kKeyQueueMask;
    return BurgerKeyBuffer[i].byte;
}

/* KeyboardKbhit (BurgerLib InKeyboardWin95). */
unsigned int KeyboardKbhit(void)
{
    int32_t i;

    ProcessSystemEvents();
    for (i = BurgerKeyStart; i != BurgerKeyEnd; i = (i + 1) & kKeyQueueMask) {
        if (BurgerKeyBuffer[i].byte > 0)
            return BurgerKeyBuffer[i].byte;
    }
    return 0;
}

/* Pop the next key character, 0 included, skipping entries without one; false when none is left. */
/* KeyboardGet2 (BurgerLib InKeyboardWin95). */
bool KeyboardGet2(int *ch)
{
    int32_t i;

    ProcessSystemEvents();
    SkipBytelessKeys();
    i = BurgerKeyStart;
    if (i != BurgerKeyEnd) {
        BurgerKeyStart = (i + 1) & kKeyQueueMask;
        *ch = BurgerKeyBuffer[i].byte;
        return true;
    }
    return false;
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

/* Drop the next entry when it is the text of the key press taken just before (followsKey). */
void KeyboardDropKeyText(void)
{
    int32_t i;

    i = BurgerKeyStart;
    if (i != BurgerKeyEnd && BurgerKeyBuffer[i].kind == PressKind::Text && BurgerKeyBuffer[i].followsKey)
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

/* KeyboardGet (BurgerLib InKeyboard). */
// FUNCTION: EVNOVA 0x004f1920
int KeyboardGet(void)
{
    if (KeyboardKbhit() == 0)
        return 0;
    return KeyboardGetch();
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
        press.scan = ScanCode(e->key.scancode);
        press.mods = KeyModsOf(e->key.mod);
        press.repeat = e->key.repeat;
        press.typed = !PlatTextInputOn();
        press.ch = (uint32_t)KeyChar(e->key.scancode, e->key.key, e->key.mod);
        press.byte = (int16_t)KeyByte(e, press);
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
            press.byte = AnsiChar(ch) != 0 ? (int16_t)AnsiChar(ch) : -1;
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
