//
// Exercises a real XView scrollbar click, modeless table close and subsequent
// owner painting through the notifier. Run under the OPEN LOOK desktop.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <native.h>
#include "../lib/native/toolkits/openlook/globals.h"
#include <chrono>
#include <dlfcn.h>
#include <iostream>
#include <thread>

int program(int, char **) {
    using namespace native;
    namespace ol = linux::openlook;
    app_wnd root("Table lifecycle owner", 20, 20, 600, 400);
    modeless_wnd child(root, "Table lifecycle child", 80, 80, 450, 440);
    table_store store;
    std::vector<table_store_row> rows;
    for (table_row_id id = 1; id <= 120; ++id)
        rows.push_back({id, {{1, {"Row " + std::to_string(id), nullptr}}}});
    store.set_rows(std::move(rows));
    check alternating("Alternating", 10, 10, 120, 24);
    text_edit search("Row 78", text_edit_mode::single_line, 145, 10, 130, 24);
    button find("Find", 295, 10, 80, 24);
    for (wnd *control : std::vector<wnd *>{&alternating, &search, &find})
        control->set_parent(&child);
    table_view table(10, 50, 400, 220);
    table_view virtual_table(10, 290, 400, 130);
    virtual_table.set_model(&store).set_columns({{1, "Name", 600}})
        .set_data_mode(table_data_mode::virtualized).set_fill_last_column(false);
    virtual_table.set_parent(&child);
    table.set_model(&store).set_columns({{1, "Name", 600}}).set_fill_last_column(false);
    table.set_parent(&child);
    bool closed = false;
    bool clicked = false;
    bool scrolled = false;
    int paints_after_close = 0;
    int status = 1;
    root.on_wnd_paint.connect([&](wnd_paint_event event) {
        if (closed) ++paints_after_close;
        event.g.set_ink(rgba(0, 0, 0, 255)).draw_text("Owner still paints", point(20, 20));
        return true;
    });
    std::jthread driver;
    root.on_wnd_create.connect([&] {
        driver = std::jthread([&] {
            using namespace std::chrono_literals;
            std::this_thread::sleep_for(200ms);
            app::post([&] {
                child.create(); child.show();
                for (wnd *control : std::vector<wnd *>{&alternating, &search, &find, &table, &virtual_table}) {
                    control->create(); control->show();
                }
            });
            std::this_thread::sleep_for(500ms);
            app::post([&] {
                auto *state = ol::table_view_bindings.object_from_handle(&table);
                if (!state || !state->vertical_scrollbar) return;
                void *library = dlopen("libXtst.so.6", RTLD_NOW);
                using button = int (*)(Display *, unsigned, Bool, unsigned long);
                auto send = library ? reinterpret_cast<button>(
                    dlsym(library, "XTestFakeButtonEvent")) : nullptr;
                if (!send) return;
                const Window bar = xv_get(state->vertical_scrollbar, XV_XID);
                const int height = static_cast<int>(xv_get(state->vertical_scrollbar, XV_HEIGHT));
                XWarpPointer(ol::cached_display, None, bar, 0, 0, 0, 0, 8, height - 12);
                send(ol::cached_display, Button1, True, 0);
                send(ol::cached_display, Button1, False, 0);
                XFlush(ol::cached_display);
                clicked = true;
                dlclose(library);
            });
            std::this_thread::sleep_for(500ms);
            app::post([&] {
                scrolled = table.get_vertical_scroll_row() > 0;
                const auto *state = ol::window_state(&child);
                XEvent event{};
                event.xclient.type = ClientMessage;
                event.xclient.window = xv_get(state->frame, XV_XID);
                event.xclient.message_type = XInternAtom(ol::cached_display, "WM_PROTOCOLS", False);
                event.xclient.format = 32;
                event.xclient.data.l[0] = XInternAtom(ol::cached_display, "WM_DELETE_WINDOW", False);
                event.xclient.data.l[1] = CurrentTime;
                XSendEvent(ol::cached_display, event.xclient.window, False, NoEventMask, &event);
                XFlush(ol::cached_display);
            });
            std::this_thread::sleep_for(500ms);
            app::post([&] { closed = true; root.invalidate(); });
            std::this_thread::sleep_for(500ms);
            app::post([&] {
                if (clicked && scrolled && paints_after_close > 0 && root.get_created() && !child.get_created()) {
                    status = 0;
                    std::cout << "Table close preserves owner painting\n";
                } else std::cerr << "Table lifecycle failure: clicked=" << clicked
                    << " scrolled=" << scrolled << " paints=" << paints_after_close
                    << " root=" << root.get_created() << " child=" << child.get_created() << '\n';
                root.destroy();
            });
        });
        return true;
    });
    const int result = app::run(root);
    return result ? result : status;
}
