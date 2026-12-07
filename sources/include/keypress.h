/* keypress.h -- one entry of the key queue: a key going down or a typed character. */
#pragma once

#include <stdint.h>
#include "keycodes.h"

/* a key by what the layout puts on it: SDL's key codes (SDLK_*); a letter is its lower-case character */
enum class Key : int32_t {
    None = 0,
    Backspace = 0x08, Tab = 0x09, Return = 0x0d, Escape = 0x1b, Space = 0x20, Delete = 0x7f,
    Quote = '\'', Comma = ',', Minus = '-', Period = '.', Slash = '/', Semicolon = ';', Equals = '=',
    Plus = '+', LeftBracket = '[', Backslash = '\\', RightBracket = ']', Grave = '`',
    Digit0 = '0', Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    A = 'a', B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    CapsLock = 0x40000039,
    F1 = 0x4000003a, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    PrintScreen = 0x40000046, ScrollLock = 0x40000047, Pause = 0x40000048,
    Insert = 0x40000049, Home = 0x4000004a, PageUp = 0x4000004b, End = 0x4000004d, PageDown = 0x4000004e,
    Right = 0x4000004f, Left = 0x40000050, Down = 0x40000051, Up = 0x40000052,
    NumLock = 0x40000053, KpDivide = 0x40000054, KpMultiply = 0x40000055, KpMinus = 0x40000056,
    KpPlus = 0x40000057, KpEnter = 0x40000058,
    Kp1 = 0x40000059, Kp2, Kp3, Kp4, Kp5, Kp6, Kp7, Kp8, Kp9, Kp0, KpPeriod,
    KpEquals = 0x40000067, KpComma = 0x40000085,
    LCtrl = 0x400000e0, LShift, LAlt, LGui, RCtrl, RShift, RAlt, RGui,
    Mode = 0x40000101,          /* AltGr on Linux */
};

enum KeyMod : uint8_t { kModShift = 1, kModCtrl = 2, kModAlt = 4, kModGui = 8 };

enum class PressKind : uint8_t { Key, Text };

/* one entry of the key queue: a key going down (Key) or a typed character (Text) */
struct KeyPress {
    PressKind kind = PressKind::Key;
    Key key = Key::None;        /* Key: the key; keypad navigation with Num Lock off (not on macOS) */
    ScanCode scan = kScanNone;  /* Key: the physical key, for the bindings */
    uint8_t mods = 0;           /* Key: KeyMod bits held at the press */
    bool repeat = false;        /* Key: auto-repeat */
    bool typed = false;         /* Key: text input was off, so ch is the typed character and no Text follows */
    bool followsKey = false;    /* Text: came right after a Key entry of the same poll batch */
    uint32_t ch = 0;            /* Key: the character the key types by the layout, 0 = none */
    uint32_t text = 0;          /* Text: the typed character (Unicode) */

    /* a Key entry for k; a key that types a character (Space, a letter, a sign) only with no Ctrl or GUI; false
       for Text */
    bool Is(Key k) const
    {
        if (kind != PressKind::Key || key != k)
            return false;
        return (int32_t)k < 0x20 || (int32_t)k >= 0x7f || (mods & (kModCtrl | kModGui)) == 0;
    }

    /* Return or the keypad's Enter */
    bool IsReturn() const { return Is(Key::Return) || Is(Key::KpEnter); }

    /* a Key entry for letter or sign c: a letter by key with no Ctrl or GUI; a sign by the character typed, or by
       key with no Ctrl or GUI; false for Text */
    bool Shortcut(uint32_t c) const
    {
        if (kind != PressKind::Key || c == 0)
            return false;
        if (c >= 'A' && c <= 'Z')
            c = c - 'A' + 'a';
        if ((mods & (kModCtrl | kModGui)) == 0 && key == (Key)c)
            return true;
        return (c < 'a' || c > 'z') && ch == c;
    }

    /* a press, not a repeat, of the bound key */
    bool IsBinding(ScanCode bound) const
    {
        return kind == PressKind::Key && !repeat && bound != kScanNone && scan == bound;
    }

    /* a Key entry for Shift, Ctrl, Alt, AltGr, GUI or Caps Lock */
    bool IsModifier() const
    {
        if (kind != PressKind::Key)
            return false;
        return (key >= Key::LCtrl && key <= Key::RGui) || key == Key::Mode || key == Key::CapsLock;
    }
};
