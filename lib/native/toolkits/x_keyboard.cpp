//
// Uses XKB physical key names rather than layout-dependent keysyms.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include "x_keyboard.h"
#include "../input_state.h"
#include "../menu_shortcut.h"
#include <native/app_wnd.h>
#include <native/canvas.h>
#include <X11/XKBlib.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <array>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <optional>
#include <string>

namespace
{
    // FocusOut also describes moves into descendants and queued old focus.
    // Only cancel a subtree after native focus has actually left it.
    bool focus_within(Display *display, Window window) {
        Window focused = None;
        int revert = 0;
        XGetInputFocus(display, &focused, &revert);
        while (focused != None && focused != PointerRoot) {
            if (focused == window) return true;
            Window root = None, parent = None, *children = nullptr;
            unsigned count = 0;
            const bool queried = XQueryTree(display, focused, &root,
                                            &parent, &children, &count);
            if (children) XFree(children);
            if (!queried || focused == root) break;
            focused = parent;
        }
        return false;
    }

    struct x_key_state
    {
        std::array<native::key_code, 256> keys{};
        bool initialized = false;
    };
    struct named_key { const char *name; native::key_code code; };
    constexpr named_key physical_keys[] = {
        {"AD01", native::key_code::q},
        {"AD02", native::key_code::w},
        {"AD03", native::key_code::e},
        {"AD04", native::key_code::r},
        {"AD05", native::key_code::t},
        {"AD06", native::key_code::y},
        {"AD07", native::key_code::u},
        {"AD08", native::key_code::i},
        {"AD09", native::key_code::o},
        {"AD10", native::key_code::p},
        {"AC01", native::key_code::a},
        {"AC02", native::key_code::s},
        {"AC03", native::key_code::d},
        {"AC04", native::key_code::f},
        {"AC05", native::key_code::g},
        {"AC06", native::key_code::h},
        {"AC07", native::key_code::j},
        {"AC08", native::key_code::k},
        {"AC09", native::key_code::l},
        {"AB01", native::key_code::z},
        {"AB02", native::key_code::x},
        {"AB03", native::key_code::c},
        {"AB04", native::key_code::v},
        {"AB05", native::key_code::b},
        {"AB06", native::key_code::n},
        {"AB07", native::key_code::m},
        {"AE01", native::key_code::digit_1},
        {"AE02", native::key_code::digit_2},
        {"AE03", native::key_code::digit_3},
        {"AE04", native::key_code::digit_4},
        {"AE05", native::key_code::digit_5},
        {"AE06", native::key_code::digit_6},
        {"AE07", native::key_code::digit_7},
        {"AE08", native::key_code::digit_8},
        {"AE09", native::key_code::digit_9},
        {"AE10", native::key_code::digit_0},
        {"FK01", native::key_code::f1},
        {"FK02", native::key_code::f2},
        {"FK03", native::key_code::f3},
        {"FK04", native::key_code::f4},
        {"FK05", native::key_code::f5},
        {"FK06", native::key_code::f6},
        {"FK07", native::key_code::f7},
        {"FK08", native::key_code::f8},
        {"FK09", native::key_code::f9},
        {"FK10", native::key_code::f10},
        {"FK11", native::key_code::f11},
        {"FK12", native::key_code::f12},
        {"LFSH", native::key_code::left_shift},
        {"RTSH", native::key_code::right_shift},
        {"LCTL", native::key_code::left_ctrl},
        {"RCTL", native::key_code::right_ctrl},
        {"LALT", native::key_code::left_alt},
        {"RALT", native::key_code::right_alt},
        {"LWIN", native::key_code::left_meta},
        {"RWIN", native::key_code::right_meta},
        {"RTRN", native::key_code::enter},
        {"KPEN", native::key_code::keypad_enter},
        {"SPCE", native::key_code::space},
        {"BKSP", native::key_code::backspace},
        {"ESC", native::key_code::escape},
        {"TAB", native::key_code::tab},
        {"UP", native::key_code::up},
        {"DOWN", native::key_code::down},
        {"LEFT", native::key_code::left},
        {"RGHT", native::key_code::right},
        {"HOME", native::key_code::home},
        {"END", native::key_code::end},
        {"PGUP", native::key_code::page_up},
        {"PGDN", native::key_code::page_down},
        {"INS", native::key_code::insert},
        {"DELE", native::key_code::delete_key},
        {"AE11", native::key_code::minus},
        {"AE12", native::key_code::equals},
        {"AB08", native::key_code::comma},
        {"AB09", native::key_code::period},
        {"AB10", native::key_code::slash},
        {"AC10", native::key_code::semicolon},
        {"AC11", native::key_code::apostrophe},
        {"AD11", native::key_code::left_bracket},
        {"AD12", native::key_code::right_bracket},
        {"BKSL", native::key_code::backslash},
        {"TLDE", native::key_code::grave},
        {"CAPS", native::key_code::caps_lock},
        {"NMLK", native::key_code::num_lock},
        {"SCLK", native::key_code::scroll_lock},
        {"PRSC", native::key_code::print_screen},
        {"PAUS", native::key_code::pause},
        {"KPAD", native::key_code::keypad_add},
        {"KPSU", native::key_code::keypad_subtract},
        {"KPMU", native::key_code::keypad_multiply},
        {"KPDV", native::key_code::keypad_divide},
        {"KPDL", native::key_code::keypad_decimal},
        {"KP0", native::key_code::keypad_0},
        {"KP1", native::key_code::keypad_1},
        {"KP2", native::key_code::keypad_2},
        {"KP3", native::key_code::keypad_3},
        {"KP4", native::key_code::keypad_4},
        {"KP5", native::key_code::keypad_5},
        {"KP6", native::key_code::keypad_6},
        {"KP7", native::key_code::keypad_7},
        {"KP8", native::key_code::keypad_8},
        {"KP9", native::key_code::keypad_9},
    };
}
namespace
{
    // One input context per display. Its root client window outlives every
    // Native window, and the focus window moves with each key.
    XIC input_context(Display *display) {
        static Display *owner = nullptr;
        static XIC context = nullptr;
        if (owner == display)
            return context;
        owner = display;
        context = nullptr;
        XSetLocaleModifiers("");
        if (XIM method = XOpenIM(display, nullptr, nullptr, nullptr)) {
            context = XCreateIC(
                method, XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
                XNClientWindow, DefaultRootWindow(display), nullptr);
        }
        return context;
    }

    // Convert XLookupString's Latin-1 bytes for a display without an IM.
    std::string latin1_to_utf8(const char *bytes, int count) {
        std::string result;
        for (int index = 0; index < count; ++index) {
            const auto byte = static_cast<unsigned char>(bytes[index]);
            if (byte < 0x80) {
                result.push_back(static_cast<char>(byte));
            } else {
                result.push_back(static_cast<char>(0xc0 | (byte >> 6)));
                result.push_back(static_cast<char>(0x80 | (byte & 0x3f)));
            }
        }
        return result;
    }

    // Return the menu command a key press with modifiers triggers.
    std::optional<int> menu_shortcut_for(native::app_wnd &window,
                                         XEvent &event, unsigned mods) {
        const char *name = XKeysymToString(XLookupKeysym(&event.xkey, 0));
        std::string key = name ? name : "";
        std::transform(key.begin(), key.end(), key.begin(),
            [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
        for (const auto &top : window.menu.tops()) {
            for (const auto &item : top.items) {
                if (item.separator || item.shortcut.empty()) continue;
                auto shortcut = native::detail::parse_menu_shortcut(item.shortcut);
                std::transform(shortcut.key.begin(), shortcut.key.end(), shortcut.key.begin(),
                    [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
                if (shortcut.key == key && shortcut.shift == bool(mods & 1) &&
                    shortcut.control == bool(mods & 2) && shortcut.alt == bool(mods & 4) &&
                    shortcut.command == bool(mods & 8))
                    return item.id;
            }
        }
        return std::nullopt;
    }

    // Compose a key press into text and hand it to the focused canvas.
    bool deliver_x_text(native::wnd &owner, XEvent &event) {
        if (event.xkey.state & (ControlMask | Mod1Mask))
            return false;
        XIC context = input_context(event.xkey.display);
        char text[64]{};
        KeySym symbol = NoSymbol;
        std::string composed;
        if (context) {
            XSetICValues(context, XNFocusWindow, event.xkey.window, nullptr);
            // A dead key or compose sequence in progress: no text yet.
            if (XFilterEvent(&event, event.xkey.window))
                return true;
            Status status = 0;
            const int count = Xutf8LookupString(context, &event.xkey, text,
                                                sizeof text - 1, &symbol,
                                                &status);
            if (status == XLookupChars || status == XLookupBoth)
                composed.assign(text, static_cast<std::size_t>(count));
        } else {
            const int count = XLookupString(&event.xkey, text, sizeof text,
                                            &symbol, nullptr);
            composed = latin1_to_utf8(text, count);
        }
        return !composed.empty() &&
               native::detail::deliver_canvas_text(owner, composed);
    }
}

namespace native::detail
{
    bool dispatch_x_tab(wnd &owner, XEvent &event) {
        if (event.type != KeyPress && event.type != KeyRelease) return false;
        const auto symbol = XLookupKeysym(&event.xkey, 0);
        const auto key = symbol == XK_Tab || symbol == XK_ISO_Left_Tab ? key_code::tab :
            symbol == XK_Return ? key_code::enter :
            symbol == XK_KP_Enter ? key_code::keypad_enter : key_code::unknown;
        unsigned mods = (event.xkey.state & ShiftMask ? 1 : 0) |
            (event.xkey.state & ControlMask ? 2 : 0) |
            (event.xkey.state & Mod1Mask ? 4 : 0) |
            (event.xkey.state & Mod4Mask ? 8 : 0);
        wnd *target = &owner;
        if (dynamic_cast<app_wnd *>(&owner))
            if (auto *focused = input_target(owner)) target = focused;
        return target->on_native_tab({key, event.type == KeyPress ?
            key_action::press : key_action::release, false,
            static_cast<key_modifiers>(mods)});
    }

    bool dispatch_x_keyboard(wnd &owner, XEvent &event) {
        if (dispatch_x_tab(owner, event)) return true;
        const window_guard guard(owner);
        if (event.type == FocusIn) { owner.on_native_focus(true); return !guard.alive(); }
        if (event.type == FocusOut) {
            if (!focus_within(event.xfocus.display, event.xfocus.window))
                owner.on_native_focus(false);
            return !guard.alive();
        }
        if (event.type == ButtonPress) {
            reset_input(owner);
            if (!guard.alive()) return true;
            XSetInputFocus(event.xbutton.display, event.xbutton.window,
                RevertToParent, CurrentTime);
            owner.on_native_focus(true);
            return !guard.alive();
        }
        if (event.type != KeyPress && event.type != KeyRelease) return false;
        if (!owner.get_input_enabled()) { reset_input(owner); return true; }
        auto *state = peer_state<x_key_state>(owner);
        if (!state) { state = new x_key_state; assign_peer_state(owner, state); }
        if (!state->initialized) {
            Bool supported = False;
            XkbSetDetectableAutoRepeat(event.xkey.display, True, &supported);
            XkbDescPtr keyboard = XkbGetMap(event.xkey.display, 0, XkbUseCoreKbd);
            if (keyboard)
                XkbGetNames(event.xkey.display, XkbKeyNamesMask, keyboard);
            if (keyboard && keyboard->names && keyboard->names->keys) {
                for (int i = keyboard->min_key_code; i <= keyboard->max_key_code; ++i)
                    for (const auto &entry : physical_keys)
                        if (std::strncmp(keyboard->names->keys[i].name, entry.name, 4) == 0)
                            state->keys[i] = entry.code;
            }
            if (keyboard) XkbFreeKeyboard(keyboard, XkbAllComponentsMask, True);
            state->initialized = true;
        }
        // Old servers emit a release/press pair for repeat; suppress that release.
        if (event.type == KeyRelease && XPending(event.xkey.display)) {
            XEvent next;
            XPeekEvent(event.xkey.display, &next);
            if (next.type == KeyPress && next.xkey.keycode == event.xkey.keycode &&
                next.xkey.time == event.xkey.time) return true;
        }
        const key_code code = event.xkey.keycode < state->keys.size() ?
            state->keys[event.xkey.keycode] : key_code::unknown;
        unsigned mods = 0;
        if (event.xkey.state & ShiftMask) mods |= unsigned(key_modifiers::shift);
        if (event.xkey.state & ControlMask) mods |= unsigned(key_modifiers::ctrl);
        if (event.xkey.state & Mod1Mask) mods |= unsigned(key_modifiers::alt);
        if (event.xkey.state & Mod4Mask) mods |= unsigned(key_modifiers::meta);
        if (event.xkey.state & LockMask) mods |= unsigned(key_modifiers::caps_lock);
        if (event.xkey.state & XkbKeysymToModifiers(event.xkey.display, XK_Num_Lock))
            mods |= unsigned(key_modifiers::num_lock);
        const bool press = event.type == KeyPress;
        // X state precedes the event. Account for the changing modifier itself.
        unsigned bit = 0;
        if (code == key_code::left_shift || code == key_code::right_shift) bit = 1;
        if (code == key_code::left_ctrl || code == key_code::right_ctrl) bit = 2;
        if (code == key_code::left_alt || code == key_code::right_alt) bit = 4;
        if (code == key_code::left_meta || code == key_code::right_meta) bit = 8;
        if (bit) {
            const auto other = code == key_code::left_shift ? key_code::right_shift :
                code == key_code::right_shift ? key_code::left_shift :
                code == key_code::left_ctrl ? key_code::right_ctrl :
                code == key_code::right_ctrl ? key_code::left_ctrl :
                code == key_code::left_alt ? key_code::right_alt :
                code == key_code::right_alt ? key_code::left_alt :
                code == key_code::left_meta ? key_code::right_meta : key_code::left_meta;
            if (press || key_held(owner, other)) mods |= bit;
            else mods &= ~bit;
        }
        // Menu accelerators retain their toolkit handler; only skip physical
        // delivery here. Previously delivered repeats/releases remain paired.
        if (press && !key_held(owner, code)) {
            if (auto *window = dynamic_cast<app_wnd *>(&owner);
                window && menu_shortcut_for(*window, event, mods))
                return false;
        }
        // Without toolkit focus on a canvas, keys arrive at its top-level
        // window. A focused canvas owns them, as on the other backends.
        wnd *receiver = &owner;
        if (dynamic_cast<app_wnd *>(&owner)) {
            if (auto *target = dynamic_cast<canvas *>(input_target(owner)))
                receiver = target;
        }
        const bool consumed = receiver->on_native_key({code, press ? key_action::press : key_action::release,
            press && key_held(*receiver, code), static_cast<key_modifiers>(mods)});
        if (consumed || !guard.alive()) return true;
        if (!press) return false;
        // Keys taken by a focused canvas never reach the toolkit's menu
        // accelerators, so its shortcuts are honored here.
        if (dynamic_cast<canvas *>(receiver)) {
            wnd *root = receiver;
            while (root->get_parent()) root = root->get_parent();
            if (auto *window = dynamic_cast<app_wnd *>(root))
                if (const auto id = menu_shortcut_for(*window, event, mods)) {
                    window->on_native_menu(*id);
                    return true;
                }
        }
        return deliver_x_text(*receiver, event);
    }
}
