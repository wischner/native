//
// Implements Vision's acceptance workbench. It exercises, through public
// API only, the features that no other Vision window presents: masked
// password entry, a non-client tab strip, standard command icons, eager
// resize/dither filters, a persistent launch counter, screen geometry,
// drag pointer capture, icon text and a theme-painted derived canvas.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "vision_workbench.h"
#include <native.h>
#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace
{
    using namespace native;

    // Standard icon identifiers and their user-visible names.
    const std::array<std::pair<standard_icon_id, const char *>, 12> icons{{
        {standard_icon_id::file_new, "New"},
        {standard_icon_id::file_open, "Open"},
        {standard_icon_id::file_save, "Save"},
        {standard_icon_id::file_save_as, "Save as"},
        {standard_icon_id::file_close, "Close"},
        {standard_icon_id::cut, "Cut"},
        {standard_icon_id::copy, "Copy"},
        {standard_icon_id::paste, "Paste"},
        {standard_icon_id::undo, "Undo"},
        {standard_icon_id::redo, "Redo"},
        {standard_icon_id::print, "Print"},
        {standard_icon_id::find, "Find"}}};

    // Fill a 32x32 colour gradient with diagonals so filters are visible.
    void fill_gradient(img &image) {
        for (int y = 0; y < 32; ++y)
            for (int x = 0; x < 32; ++x)
                image.pixels()[y * 32 + x] = x == y || x == 31 - y
                    ? rgba(0, 0, 0, 255)
                    : rgba(static_cast<std::uint8_t>(x * 8),
                           static_cast<std::uint8_t>(y * 8), 160, 255);
    }

    //
    // A keyboard-focusable derived canvas that paints a theme button and
    // focus indicator. Space, Enter or a click toggles its selected state.
    //
    class toggle_swatch final : public canvas
    {
    public:
        toggle_swatch() : canvas(20, 104, 240, 52) {
            set_tab_order(2);
            set_horizontal_scrollbar_policy(scrollbar_policy::never);
            set_vertical_scrollbar_policy(scrollbar_policy::never);
            on_wnd_paint.connect([this](wnd_paint_event event) {
                paint(event.g); return true;
            });
            on_key.connect([this](key_event event) {
                if (event.action != key_action::press ||
                    (event.key != key_code::space &&
                     event.key != key_code::enter)) return false;
                toggle(); return true;
            });
            on_mouse_click.connect([this](mouse_event event) {
                if (event.button != mouse_button::left ||
                    event.action != mouse_action::release) return false;
                focus(); toggle(); return true;
            });
        }
        // Emits the new selected state after a user toggle.
        native::signal<bool> on_toggle;
    private:
        void toggle() {
            _selected = !_selected;
            invalidate();
            on_toggle.emit(_selected);
        }
        void paint(gpx &graphics) {
            auto appearance = theme::create(graphics);
            const rect area = get_client_bounds();
            theme::state state;
            state.selected = _selected;
            state.pressed = _selected;
            state.focused = get_focused();
            graphics.set_ink(appearance->get_content_background_color())
                .draw_rect(area, true);
            const rect face(static_cast<coord>(area.x1() + 6),
                            static_cast<coord>(area.y1() + 6),
                            static_cast<dim>(area.w() - 12),
                            static_cast<dim>(area.h() - 12));
            appearance->draw_button(face, _selected
                ? "Custom control: on" : "Custom control: off", state);
            if (state.focused)
                appearance->draw_focus(face, state);
        }
        bool _selected = false;
    };

    class workbench_window final : public app_wnd
    {
    public:
        workbench_window()
            : app_wnd("Vision UAT Workbench", 60, 60, 860, 620),
              _sheets(*this, window_edge::bottom, 26), _status(*this),
              _launches("uat.workbench.launches", 0), _source(32, 32) {
            fill_gradient(_source);
            set_icon_text("UAT bench");
            _password.set_tab_order(1);
            _increment.set_tab_order(3);
            _reset.set_tab_order(4);
            _icon_text.set_tab_order(5);
            std::vector<std::string> sheets;
            for (int index = 1; index <= 16; ++index)
                sheets.push_back("Sheet " + std::to_string(index));
            _sheets.set_items(std::move(sheets)).set_selected_index(0);
            connect_events();
            on_wnd_create.connect([this] { create_children(); return true; });
            on_wnd_paint.connect([this](wnd_paint_event event) {
                paint(event.g); return true;
            });
        }
        // Tear down native children while their callback state is alive.
        ~workbench_window() override { destroy(); }
    private:
        void connect_events() {
            _password.on_change.connect([this](std::string) {
                report("Password length " +
                       std::to_string(_password.get_length()) +
                       " characters; text is never displayed.");
                return true;
            });
            _swatch.on_toggle.connect([this](bool on) {
                report(on ? "Custom control selected."
                          : "Custom control cleared.");
                return true;
            });
            _increment.on_click.connect([this] {
                store([this] { _launches = _launches.get_value() + 1; });
                return true;
            });
            _reset.on_click.connect([this] {
                store([this] { _launches.reset(); });
                return true;
            });
            _icon_text.on_click.connect([this] {
                _icon_label = _icon_label == "UAT bench" ? "" : "UAT bench";
                set_icon_text(_icon_label);
                report(_icon_label.empty()
                    ? "Icon text cleared; it follows the title."
                    : "Icon text set to \"UAT bench\".");
                return true;
            });
            _sheets.on_selection_change.connect([this](int index) {
                report("Tab strip selected Sheet " +
                       std::to_string(index + 1) + ".");
                return true;
            });
            _sheets.on_activate.connect([this](int index) {
                report("Tab strip activated Sheet " +
                       std::to_string(index + 1) + ".");
                return true;
            });
            connect_capture();
        }

        void connect_capture() {
            _capture_area.set_horizontal_scrollbar_policy(scrollbar_policy::never);
            _capture_area.set_vertical_scrollbar_policy(scrollbar_policy::never);
            _capture_area.on_wnd_paint.connect([this](wnd_paint_event event) {
                paint_capture(event.g); return true;
            });
            _capture_area.on_mouse_click.connect([this](mouse_event event) {
                if (event.button != mouse_button::left) return false;
                if (event.action == mouse_action::press) {
                    std::string error;
                    _capture_area.focus();
                    _drag = _capture_area.capture_mouse({}, error);
                    _capture_text = _drag ? "Drag capture active"
                                          : "Not captured: " + error;
                } else {
                    if (_drag) _drag->release();
                    _drag.reset();
                    _capture_text = "Released at " + text(event.position);
                }
                _capture_area.invalidate();
                return true;
            });
            _capture_area.on_mouse_move.connect([this](point position) {
                _pointer = position;
                _capture_area.invalidate();
                return false;
            });
            _capture_area.on_mouse_cancel.connect([this](mouse_cancel_reason) {
                _drag.reset();
                _capture_text = "Capture cancelled by the system.";
                _capture_area.invalidate();
                return false;
            });
        }

        void create_children() {
            for (auto *child : std::vector<wnd *>{&_password, &_swatch,
                     &_capture_area, &_increment, &_reset, &_icon_text}) {
                child->set_parent(this);
                child->create();
                child->show();
            }
            store([this] { _launches = _launches.get_value() + 1; });
            _password.focus();
        }

        // Apply a configuration change and report failures without throwing.
        template<typename F>
        void store(F change) {
            try {
                change();
                _launch_text = "Launch counter: " +
                    std::to_string(_launches.reload());
            } catch (const std::exception &error) {
                _launch_text = std::string("Configuration error: ") +
                    error.what();
            }
            invalidate();
        }

        void report(const std::string &message) {
            _status.set_text(message);
        }

        static std::string text(point position) {
            return "(" + std::to_string(position.x) + ", " +
                   std::to_string(position.y) + ")";
        }

        static std::string text(const rect &bounds) {
            return std::to_string(bounds.x1()) + "," +
                   std::to_string(bounds.y1()) + " " +
                   std::to_string(bounds.w()) + "x" +
                   std::to_string(bounds.h());
        }

        void paint_capture(gpx &graphics) {
            const rect area = _capture_area.get_client_bounds();
            const auto supported = _capture_area.get_mouse_capabilities();
            graphics.set_ink(rgba(255, 255, 255, 255)).draw_rect(area, true)
                .set_ink(rgba(0, 0, 0, 255)).draw_rect(area)
                .set_font(font_t::stock(font_role::control));
            const std::array<std::string, 4> lines{
                "Press here, drag outside, release.",
                std::string("Drag capture: ") +
                    (supported.drag_capture ? "supported" : "unavailable"),
                "Pointer " + text(_pointer),
                _capture_text};
            int y = int(area.y1()) + 8;
            for (const auto &line : lines) {
                graphics.draw_text(line, point(static_cast<coord>(area.x1() + 8),
                                               static_cast<coord>(y)));
                y += 24;
            }
        }

        void paint(gpx &graphics) {
            graphics.set_ink(rgba(0, 0, 0, 255))
                .set_font(font_t::stock(font_role::control));
            graphics.draw_text("Password (masked):", point(20, 14));
            graphics.draw_text("Derived theme-painted canvas:", point(20, 80));
            graphics.draw_text("Drag pointer capture:", point(20, 164));
            graphics.draw_text(_launch_text, point(20, 410));
            paint_icons(graphics, 320, 14);
            paint_filters(graphics, 320, 170);
            paint_screens(graphics, 320, 340);
        }

        void paint_icons(gpx &graphics, int left, int top) {
            graphics.draw_text("Standard icons:", point(left, top));
            for (std::size_t index = 0; index < icons.size(); ++index) {
                const int x = left + static_cast<int>(index % 6) * 86;
                const int y = top + 26 + static_cast<int>(index / 6) * 60;
                const auto image = standard_icon(icons[index].first);
                if (image)
                    graphics.draw_img(*image, rect(x, y, 24, 24));
                else
                    graphics.draw_rect(rect(x, y, 24, 24));
                // Name every command; mark those without stock artwork.
                graphics.draw_text(icons[index].second, point(x, y + 28));
                if (!image) graphics.draw_text("(none)", point(x, y + 44));
            }
        }

        void paint_filters(gpx &graphics, int left, int top) {
            graphics.draw_text("Original, nearest x3, linear x3, dither:",
                               point(left, top));
            const img nearest = _source >> resize(96, 96, image_filter::nearest);
            const img linear = _source >> resize(96, 96, image_filter::linear);
            const img dithered = _source >> resize(96, 96) >> dither();
            graphics.draw_img(_source, point(left, top + 26));
            graphics.draw_img(nearest, point(left + 50, top + 26));
            graphics.draw_img(linear, point(left + 160, top + 26));
            graphics.draw_img(dithered, point(left + 270, top + 26));
        }

        void paint_screens(gpx &graphics, int left, int top) {
            const auto &screens = screen::detect();
            graphics.draw_text("Screens: " + std::to_string(screens.size()) +
                "; virtual " + text(screen::virtual_bounds()),
                point(left, top));
            int y = top + 24;
            for (const auto &display : screens) {
                graphics.draw_text("#" + std::to_string(display.index()) +
                    (display.is_primary() ? " primary " : " ") +
                    text(display.bounds()) + ", work " +
                    text(display.work_area()), point(left, y));
                y += 22;
            }
        }

        password_edit _password{20, 36, 240, 28};
        toggle_swatch _swatch;
        canvas _capture_area{20, 186, 260, 112};
        button _increment{"Increment counter", 20, 320, 160, 30};
        button _reset{"Reset counter", 190, 320, 120, 30};
        button _icon_text{"Toggle icon text", 20, 360, 160, 30};
        tab_strip _sheets;
        status_bar _status;
        configuration<int> _launches;
        img _source;
        std::optional<mouse_capture> _drag;
        point _pointer;
        std::string _capture_text = "No capture yet.";
        std::string _launch_text = "Launch counter: not read";
        std::string _icon_label = "UAT bench";
    };
}

namespace vision
{
    int run_workbench() {
        workbench_window window;
        return app::run(window);
    }
}
