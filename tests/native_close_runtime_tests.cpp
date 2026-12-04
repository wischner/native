//
// Sends a real native close request, verifies cancellation keeps the window
// alive, and then accepts a second request through the same portable policy.
// With --owned-collections it repeats Vision's Collection Controls window:
// an owned modeless window holding an accordion of icon views, a tree view
// and a check box stays open for a while, then the window manager's close
// (OPEN LOOK "Quit") must remove the whole native window, not just its
// children, and leave the owner running.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native.h>
#include <chrono>
#include <functional>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>
#if defined(_WIN32)
#include "../lib/native/platforms/windows/globals.h"
#elif defined(__APPLE__)
#include "../lib/native/platforms/mac/globals.h"
#elif defined(__HAIKU__)
#include "../lib/native/platforms/haiku/globals.h"
#elif defined(NATIVE_CLOSE_WAYLAND) || defined(NATIVE_CLOSE_ELEMENTARY)
#include "../lib/native/toolkits/wayland/globals.h"
#elif defined(NATIVE_CLOSE_SDL2)
#include <SDL2/SDL.h>
#include "../lib/native/toolkits/sdl2/globals.h"
#elif defined(NATIVE_CLOSE_X11)
#include "../lib/native/toolkits/x11/globals.h"
#elif defined(NATIVE_CLOSE_MOTIF)
#include "../lib/native/toolkits/openmotif/globals.h"
#elif defined(NATIVE_CLOSE_OPENLOOK)
#include "../lib/native/toolkits/openlook/globals.h"
#elif defined(NATIVE_CLOSE_WMAKER)
#include "../lib/native/toolkits/wmaker/globals.h"
#elif defined(NATIVE_CLOSE_GEMIX)
#include "../lib/native/toolkits/gemix/globals.h"
#endif

namespace
{
    class close_window final : public native::app_wnd
    {
    public:
        close_window() : app_wnd("Native close policy", 60, 60, 240, 120) {}
        bool accept = false;
        bool failed = false;
        int requests = 0;
        void request_close() override {
            ++requests;
            if (accept)
                app_wnd::request_close();
        }
    };
    // Enter through the actual window-system close translation.
    void native_close(native::app_wnd &window) {
#if defined(_WIN32)
        PostMessageW(windows::wnd_bindings.handle_from_object(&window),
                     WM_CLOSE, 0, 0);
#elif defined(__APPLE__)
        [mac::wnd_bindings.handle_from_object(&window) performClose:nil];
#elif defined(__HAIKU__)
        haiku::wnd_bindings.handle_from_object(&window)->PostMessage(
            B_QUIT_REQUESTED);
#elif defined(NATIVE_CLOSE_WAYLAND) || defined(NATIVE_CLOSE_ELEMENTARY)
        gboolean handled = false;
        g_signal_emit_by_name(linux::wayland::state(window).widget, "close-request", &handled);
#elif defined(NATIVE_CLOSE_SDL2)
        SDL_Event event{};
        event.type = SDL_WINDOWEVENT;
        event.window.event = SDL_WINDOWEVENT_CLOSE;
        event.window.windowID = SDL_GetWindowID(
            linux::sdl2::wnd_bindings.handle_from_object(&window));
        SDL_PushEvent(&event);
#elif defined(NATIVE_CLOSE_GEMIX)
        WORD message[8] = {
            WM_CLOSED, linux::gemix::runtime.appl_id,
            0,         linux::gemix::wnd_bindings.handle_from_object(&window),
            0,         0,
            0,         0};
        appl_write(linux::gemix::runtime.appl_id, sizeof(message), message);
#else
        Display *display = nullptr;
        Window handle = None;
#if defined(NATIVE_CLOSE_X11)
        Widget shell = linux::x11::shell_bindings.handle_from_object(&window);
        display = XtDisplay(shell);
        handle = XtWindow(shell);
#elif defined(NATIVE_CLOSE_MOTIF)
        Widget shell =
            linux::openmotif::shell_bindings.handle_from_object(&window);
        display = XtDisplay(shell);
        handle = XtWindow(shell);
#elif defined(NATIVE_CLOSE_OPENLOOK)
        auto frame = linux::openlook::window_state(&window)->frame;
        display = linux::openlook::cached_display;
        handle = static_cast<Window>(xv_get(frame, XV_XID));
#elif defined(NATIVE_CLOSE_WMAKER)
        display = linux::wmaker::display;
        handle = WMWidgetXID(linux::wmaker::state(&window)->window);
#endif
        XEvent event{};
        event.xclient.type = ClientMessage;
        event.xclient.display = display;
        event.xclient.window = handle;
        event.xclient.message_type =
            XInternAtom(display, "WM_PROTOCOLS", False);
        event.xclient.format = 32;
        event.xclient.data.l[0] =
            XInternAtom(display, "WM_DELETE_WINDOW", False);
        event.xclient.data.l[1] = CurrentTime;
        XSendEvent(display, handle, False, NoEventMask, &event);
        XFlush(display);
#endif
    }

#if defined(NATIVE_CLOSE_X11) || defined(NATIVE_CLOSE_MOTIF) || \
    defined(NATIVE_CLOSE_OPENLOOK) || defined(NATIVE_CLOSE_WMAKER)
    Display *close_display() {
#if defined(NATIVE_CLOSE_X11)
        return XtDisplay(linux::x11::shell_bindings.handle_from_object(
            native::app::main_wnd()));
#elif defined(NATIVE_CLOSE_MOTIF)
        return XtDisplay(linux::openmotif::shell_bindings.handle_from_object(
            native::app::main_wnd()));
#elif defined(NATIVE_CLOSE_OPENLOOK)
        return linux::openlook::cached_display;
#else
        return linux::wmaker::display;
#endif
    }

    // Count viewable X windows titled `title`, wherever the window manager
    // reparented them. A dismissed frame must not remain on screen even when
    // the portable object already reports that it is destroyed.
    int viewable_titled(Display *display, Window window, const std::string &title) {
        int count = 0;
        XWindowAttributes attributes{};
        if (XGetWindowAttributes(display, window, &attributes) &&
            attributes.map_state == IsViewable) {
            char *name = nullptr;
            if (XFetchName(display, window, &name) && name) {
                count += title == name;
                XFree(name);
            }
        } else if (window != DefaultRootWindow(display)) {
            return 0;
        }
        Window root = None, parent = None, *children = nullptr;
        unsigned int total = 0;
        if (XQueryTree(display, window, &root, &parent, &children, &total)) {
            for (unsigned int index = 0; index < total; ++index)
                count += viewable_titled(display, children[index], title);
            if (children)
                XFree(children);
        }
        return count;
    }

    int native_titled_windows(const std::string &title) {
        Display *display = close_display();
        XSync(display, False);
        return viewable_titled(display, DefaultRootWindow(display), title);
    }
#define NATIVE_CLOSE_COUNTS_WINDOWS 1
#else
    int native_titled_windows(const std::string &) { return 0; }
#endif

    std::vector<native::icon_view_item> collection_items(const std::string &prefix, int count) {
        std::vector<native::icon_view_item> items;
        for (int index = 0; index < count; ++index) {
            auto thumbnail = std::make_shared<native::img>(48, 48);
            thumbnail->get_gpx().clear(native::rgba(
                static_cast<std::uint8_t>(40 + index * 9), 90, 160, 255));
            items.push_back({prefix + " " + std::to_string(index + 1), thumbnail,
                             static_cast<std::uint64_t>(index + 1), true});
        }
        return items;
    }

    std::vector<native::tree_view_item> collection_tree() {
        return {native::tree_view_item(
            "Project", nullptr, 100,
            {native::tree_view_item("include", nullptr, 110,
                                    {native::tree_view_item("native.h", nullptr, 111)}, true),
             native::tree_view_item("lib", nullptr, 120,
                                    {native::tree_view_item("tree_view.cpp", nullptr, 121)}, true)},
            true)};
    }

    // The same control set and geometry as Vision's Collection Controls.
    class collection_window final : public native::modeless_wnd
    {
    public:
        explicit collection_window(native::app_wnd &owner)
            : modeless_wnd(owner, title, 230, 130, 760, 500)
            , _shapes(collection_items("Shape", 20), 0, 0, 330, 300)
            , _colors(collection_items("Color", 16), 0, 0, 330, 300)
            , _backgrounds(collection_items("Background", 14), 0, 0, 330, 300)
            , _libraries(20, 52, 330, 390)
            , _tree(collection_tree(), 370, 52, 370, 390)
            , _three_dimensional("3-D outline", 600, 12, 140, 28) {
            _libraries.set_mode(native::accordion_mode::single);
            _libraries.add_item("Shapes", _shapes);
            _libraries.add_item("Colors", _colors);
            _libraries.add_item("Backgrounds", _backgrounds);
            on_wnd_create.connect([this] {
                for (native::wnd *child : {static_cast<native::wnd *>(&_libraries),
                                           static_cast<native::wnd *>(&_tree),
                                           static_cast<native::wnd *>(&_three_dimensional)}) {
                    child->set_parent(this);
                    child->create();
                    child->show();
                }
                return true;
            });
        }
        static constexpr const char *title = "Native owned collections close";
        // Exercise the window the way a user browsing it would.
        void browse() {
            _libraries.set_expanded_index(1);
            _colors.set_selected_index(3);
            _tree.set_selected_item(111);
        }

    private:
        native::icon_view _shapes;
        native::icon_view _colors;
        native::icon_view _backgrounds;
        native::accordion _libraries;
        native::tree_view _tree;
        native::check _three_dimensional;
    };

    // Open the collection window, leave it up, close it natively, and require
    // both the portable object and the native window to be gone.
    int run_owned_collections() {
        native::app_wnd owner("Native close owner", 20, 20, 300, 160);
        collection_window collections(owner);
        std::optional<native::ui_dispatch_scope> delivery;
        std::optional<std::jthread> ticker;
        enum class phase { browsing, closing, done } stage = phase::browsing;
        std::string failure;
        int visible_before = -1, visible_after = -1;
        const auto start = std::chrono::steady_clock::now();
        // One step per ticker turn. Re-posting a step from itself would keep
        // some backends draining posted work without reading window events.
        std::function<void()> step = [&] {
            if (stage == phase::done)
                return;
            const auto elapsed = std::chrono::steady_clock::now() - start;
            if (stage == phase::browsing && elapsed > std::chrono::milliseconds(800) &&
                collections.get_created()) {
                collections.browse();
            }
            if (stage == phase::browsing && elapsed > std::chrono::seconds(2)) {
                visible_before = native_titled_windows(collection_window::title);
                stage = phase::closing;
                native_close(collections);
            } else if (stage == phase::closing && elapsed > std::chrono::seconds(4)) {
                visible_after = native_titled_windows(collection_window::title);
#if defined(NATIVE_CLOSE_COUNTS_WINDOWS)
                if (visible_before != 1)
                    failure = "expected one visible native window before closing";
                else
#endif
                if (collections.get_created())
                    failure = "the owned window still reports that it is created";
                else if (visible_after != 0)
                    failure = "the native window is still on screen";
                else if (!owner.get_created())
                    failure = "closing the owned window closed its owner";
                stage = phase::done;
                // Report now: a frame left behind can also keep the event
                // loop from finishing.
                if (!failure.empty())
                    std::cerr << "Owned collection close failed: " << failure
                              << " (before=" << visible_before
                              << ", after=" << visible_after << ")" << std::endl;
                owner.destroy();
            } else if (elapsed > std::chrono::seconds(10)) {
                failure = "timed out";
                stage = phase::done;
                owner.destroy();
            }
        };
        owner.on_wnd_create.connect([&] {
            collections.create();
            collections.show();
            delivery.emplace(owner);
            ticker.emplace([sender = delivery->sender(), &step](std::stop_token stop) {
                while (!stop.stop_requested()) {
                    sender.post_latest([&step](native::wnd &) { step(); });
                    std::this_thread::sleep_for(std::chrono::milliseconds(20));
                }
            });
            return false;
        });
        native::app::run(owner);
        if (ticker)
            ticker->request_stop();
        if (delivery)
            delivery->close();
        if (!failure.empty() && stage != phase::done)
            std::cerr << "Owned collection close failed: " << failure << '\n';
        return failure.empty() ? 0 : 1;
    }
} // namespace
int program(int argc, char **argv) {
    if (argc > 1 && std::string_view(argv[1]) == "--owned-collections")
        return run_owned_collections();
    close_window window;
    std::optional<native::ui_dispatch_scope> delivery;
    std::optional<std::jthread> ticker;
    window.on_wnd_create.connect([&] {
        delivery.emplace(window);
        native::app::post([&] { native_close(window); });
        ticker.emplace([sender = delivery->sender()](std::stop_token stop) {
            const auto deadline =
                std::chrono::steady_clock::now() + std::chrono::seconds(8);
            while (!stop.stop_requested()) {
                sender.post_latest([deadline](native::wnd &target) {
                    auto &window = static_cast<close_window &>(target);
                    if (window.requests == 1 && !window.accept) {
                        window.failed |= !window.get_created();
                        window.accept = true;
                        native_close(window);
                    } else if (window.requests > 2 ||
                               std::chrono::steady_clock::now() > deadline) {
                        window.failed = true;
                        window.destroy();
                    }
                });
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        });
        return false;
    });
    native::app::run(window);
    if (ticker)
        ticker->request_stop();
    if (delivery)
        delivery->close();
    const bool passed = !window.failed && window.accept &&
                        window.requests == 2 && !window.get_created();
    if (!passed)
        std::cerr << "Native close policy failed: requests="
                  << window.requests << '\n';
    return passed ? 0 : 1;
}
