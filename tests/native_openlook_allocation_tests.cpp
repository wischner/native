//
// Reproduces SDK-only allocation behavior without linking Native.
// Controls isolate native fields, menus and TextSW teardown.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include <xview/xview.h>
#include <xview/frame.h>
#include <xview/panel.h>
#include <xview/openmenu.h>
#include <cstdlib>
#include <array>
#include <cstring>
int main(int argc, char **argv) {
    const int scenario = argc > 1 ? std::atoi(argv[1]) : 0;
    xv_init(XV_INIT_ARGC_PTR_ARGV, &argc, argv, nullptr);
    Frame frame = static_cast<Frame>(xv_create(XV_NULL, FRAME, nullptr));
    Panel panel = static_cast<Panel>(xv_create(frame, PANEL, nullptr));
    if (scenario == 1)
        xv_create(panel, PANEL_TEXT, PANEL_VALUE, "text", nullptr);
    if (scenario == 3)
        xv_create(panel,
                  PANEL_MULTILINE_TEXT,
                  PANEL_VALUE,
                  "multiline text",
                  PANEL_VALUE_FONT,
                  xv_get(panel, WIN_FONT),
                  nullptr);
    if (scenario == 2) {
        Menu menu =
            static_cast<Menu>(xv_create(XV_NULL, MENU_COMMAND_MENU, nullptr));
        Menu_item item = static_cast<Menu_item>(xv_create(
            XV_NULL, MENUITEM, MENU_RELEASE, MENU_STRING, "item", nullptr));
        xv_set(menu, MENU_APPEND_ITEM, item, nullptr);
        xv_destroy(menu);
    }
    if (scenario == 4) {
        auto field = xv_create(panel, PANEL_TEXT, PANEL_VALUE,
            "/tmp/a long filename for a narrow native file chooser.txt", nullptr);
        xv_set(frame, XV_SHOW, TRUE, nullptr);
        for (int width : std::array<int, 8>{160, 60, 24, 8, 1, 32, 80, 200}) {
            xv_set(field, PANEL_VALUE_DISPLAY_WIDTH, width, nullptr);
            panel_paint(panel, PANEL_CLEAR);
            if (std::strcmp(reinterpret_cast<const char *>(xv_get(field, PANEL_VALUE)),
                    "/tmp/a long filename for a narrow native file chooser.txt") != 0)
                return 1;
        }
        xv_set(field, PANEL_VALUE, "", PANEL_VALUE_DISPLAY_WIDTH, 1, nullptr);
        panel_paint(panel, PANEL_CLEAR);
    }
    xv_destroy(frame);
}
