//
// Drives an X display the way a user does, for desktop session tests:
// finds top-level windows by title and injects pointer input through the
// XTest extension.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

// The SDKs ship the XTest runtime without its development header.
extern "C" {
int XTestFakeMotionEvent(Display *, int, int, int, unsigned long);
int XTestFakeButtonEvent(Display *, unsigned int, Bool, unsigned long);
}

namespace
{
    struct match
    {
        Window window = None;
        int count = 0;
    };

    // Collect viewable windows titled `title` below `window`.
    void find(Display *display, Window window, const std::string &title, match &result) {
        XWindowAttributes attributes{};
        if (!XGetWindowAttributes(display, window, &attributes))
            return;
        if (window != DefaultRootWindow(display) && attributes.map_state != IsViewable)
            return;
        char *name = nullptr;
        if (XFetchName(display, window, &name) && name) {
            if (title == name) {
                result.window = window;
                ++result.count;
            }
            XFree(name);
        }
        Window root = None, parent = None, *children = nullptr;
        unsigned int total = 0;
        if (XQueryTree(display, window, &root, &parent, &children, &total)) {
            for (unsigned int index = 0; index < total; ++index)
                find(display, children[index], title, result);
            if (children)
                XFree(children);
        }
    }

    // Print every viewable titled window as "x y width height title".
    void list(Display *display, Window window) {
        XWindowAttributes attributes{};
        if (!XGetWindowAttributes(display, window, &attributes))
            return;
        if (window != DefaultRootWindow(display) && attributes.map_state != IsViewable)
            return;
        char *name = nullptr;
        if (XFetchName(display, window, &name) && name) {
            int x = 0, y = 0;
            Window child = None;
            XTranslateCoordinates(display, window, DefaultRootWindow(display), 0, 0, &x, &y, &child);
            std::printf("%d %d %d %d %s\n", x, y, attributes.width, attributes.height, name);
            XFree(name);
        }
        Window root = None, parent = None, *children = nullptr;
        unsigned int total = 0;
        if (XQueryTree(display, window, &root, &parent, &children, &total)) {
            for (unsigned int index = 0; index < total; ++index)
                list(display, children[index]);
            if (children)
                XFree(children);
        }
    }

    void pause(int milliseconds) {
        std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
    }

    void move(Display *display, int x, int y) {
        XTestFakeMotionEvent(display, -1, x, y, CurrentTime);
        XSync(display, False);
    }

    void button(Display *display, unsigned int number, bool press) {
        XTestFakeButtonEvent(display, number, press ? True : False, CurrentTime);
        XSync(display, False);
    }

    int usage() {
        std::fprintf(stderr,
                     "usage: native_x_input_driver count|geometry <title>\n"
                     "       native_x_input_driver list\n"
                     "       native_x_input_driver click <x> <y> [button]\n"
                     "       native_x_input_driver press <x> <y> <button>\n"
                     "       native_x_input_driver move <x> <y>\n"
                     "       native_x_input_driver release <button>\n");
        return 2;
    }
} // namespace

int main(int argc, char **argv) {
    if (argc < 2)
        return usage();
    Display *display = XOpenDisplay(nullptr);
    if (!display) {
        std::fprintf(stderr, "cannot open the X display\n");
        return 1;
    }
    const std::string command = argv[1];
    int status = 0;
    if ((command == "count" || command == "geometry") && argc == 3) {
        match result;
        find(display, DefaultRootWindow(display), argv[2], result);
        if (command == "count") {
            std::printf("%d\n", result.count);
        } else if (result.window == None) {
            status = 1;
        } else {
            XWindowAttributes attributes{};
            XGetWindowAttributes(display, result.window, &attributes);
            int x = 0, y = 0;
            Window child = None;
            XTranslateCoordinates(display, result.window, DefaultRootWindow(display), 0, 0,
                                  &x, &y, &child);
            std::printf("%d %d %d %d\n", x, y, attributes.width, attributes.height);
        }
    } else if (command == "list" && argc == 2) {
        list(display, DefaultRootWindow(display));
    } else if (command == "click" && (argc == 4 || argc == 5)) {
        move(display, std::atoi(argv[2]), std::atoi(argv[3]));
        pause(100);
        const unsigned int number = argc == 5 ? std::atoi(argv[4]) : 1;
        button(display, number, true);
        pause(80);
        button(display, number, false);
    } else if (command == "press" && argc == 5) {
        move(display, std::atoi(argv[2]), std::atoi(argv[3]));
        pause(100);
        button(display, std::atoi(argv[4]), true);
    } else if (command == "move" && argc == 4) {
        move(display, std::atoi(argv[2]), std::atoi(argv[3]));
    } else if (command == "release" && argc == 3) {
        button(display, std::atoi(argv[2]), false);
    } else {
        status = usage();
    }
    XCloseDisplay(display);
    return status;
}
