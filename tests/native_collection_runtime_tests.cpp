//
// Exercises live collection-control and source-editor lifecycle through
// the selected backend. The posted check closes its own window, so
// toolkit sessions can run this executable unattended as a smoke test.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include <native.h>

#include "../lib/native/table_input.h"
#include "../lib/native/table_render.h"

#if defined(__HAIKU__)
#include <Application.h>
#include <List.h>
#include <MessageFilter.h>
#include <Region.h>
#include <ScrollBar.h>
#include <TabView.h>
#include <TextControl.h>
#include <TextView.h>
#include <Window.h>
#include <ColumnListView.h>
#endif

namespace
{
    int failure_count = 0;

    void expect(bool condition, const std::string &description) {
        if (condition)
            return;
        std::cerr << "FAILED: " << description << '\n';
        ++failure_count;
    }

    std::shared_ptr<const native::img> make_icon() {
        auto image = std::make_shared<native::img>(24, 24);
        image->get_gpx()
            .clear(native::rgba(0, 0, 0, 0))
            .set_ink(native::rgba(45, 110, 210, 180))
            .draw_ellipse(native::rect(2, 2, 20, 20), true);
        return image;
    }

    class runtime_virtual_model final : public native::table_model
    {
    public:
        std::size_t row_count() const override {
            return 1000000;
        }

        native::table_row_id row_id(std::size_t row) const override {
            ++id_requests;
            return static_cast<native::table_row_id>(row + 1);
        }

        native::table_cell cell(
            std::size_t row,
            native::table_column_id) const override {
            ++cell_requests;
            return {"Virtual " + std::to_string(row + 1), nullptr};
        }

        std::optional<std::size_t> find(
            const native::table_search &query) const override {
            ++find_requests;
            return query.text == "indexed"
                       ? std::optional<std::size_t>(900000)
                       : std::nullopt;
        }

        mutable std::size_t id_requests = 0;
        mutable std::size_t cell_requests = 0;
        mutable std::size_t find_requests = 0;
    };

    class collection_window final : public native::app_wnd
    {
    public:
        collection_window()
            : native::app_wnd("Collection runtime test",
                              native::rect(40, 40, 560, 680))
            , _image(make_icon())
            , _first(make_items("First"), 0, 0, 320, 180)
            , _second(make_items("Second"), 0, 0, 320, 180)
            , _command("Native body", 0, 0, 320, 80)
            , _sections(16, 16, 328, 250)
            , _list(make_list_items(), 360, 16, 176, 100)
            , _tree(make_tree_items(), 360, 16, 176, 250)
            , _table_store(make_table_rows())
            , _table(16, 280, 520, 210)
            , _code("int main() {\n    return 0;\n}\n",
                    16, 500, 520, 120)
            , _virtual_table(16, 630, 520, 34)
            , _choice({"One", "Two"}, native::combo_box_style::drop_down_list,
                      360, 120, 176, 24)
            , _editable({"10 mm", "50 mm"}, native::combo_box_style::editable,
                        360, 148, 176, 24)
            , _tab_first({"First"}, 0, 0, 100, 60)
            , _tab_second({"Second"}, 0, 0, 100, 60)
            , _tabs(360, 180, 176, 80) {
            _choice.set_selected_index(0);
            _editable.set_text("25 mm");
            _tabs.add_item("One", _tab_first);
            _tabs.add_item("Two", _tab_second);
            _first.set_selected_index(1);
            _sections.add_item("Shapes", _first);
            _sections.add_item("Colors", _second);
            _sections.add_item("Commands", _command);
            _sections.on_expanded_change.connect([this](int) {
                ++_expansion_events;
                return false;
            });
            _second.on_selection_change.connect([this](int) {
                ++_selection_events;
                return false;
            });
            _second.on_item_activate.connect([this](int) {
                ++_activation_events;
                return false;
            });
            _tree.on_selection_change.connect(
                [this](native::tree_item_id) {
                    ++_tree_selection_events;
                    return false;
                });
            _tree.on_expanded_change.connect(
                [this](native::tree_item_id, bool) {
                    ++_tree_expansion_events;
                    return false;
                });
            _tree.on_item_activate.connect(
                [this](native::tree_item_id) {
                    ++_tree_activation_events;
                    return false;
                });
            native::table_column name;
            name.id = 1;
            name.title = "Name";
            name.width = 180;
            name.sortable = true;
            native::table_column kind;
            kind.id = 2;
            kind.title = "Kind";
            kind.width = 120;
            native::table_column size;
            size.id = 3;
            size.title = "Size";
            size.width = 90;
            size.alignment = native::table_alignment::end;
            _table_store.set_groups(
                {{100, "Documents", 0, 3, true, true},
                 {200, "Images", 3, 3, true, true}});
            _table.set_columns({name, kind, size})
                .set_model(&_table_store)
                .set_data_mode(native::table_data_mode::materialized)
                .set_selection_mode(
                    native::table_selection_mode::multiple)
                .set_alternating_rows(true)
                .set_grid_lines(native::table_grid_lines::horizontal)
                .set_selected_rows({2});
            _virtual_table.set_columns({name})
                .set_model(&_virtual_model)
                .set_data_mode(native::table_data_mode::virtualized)
                .set_header_visible(false);
            _code.set_language("cpp").set_tab_width(4);
            _code.add_marker(
                {1, native::marker_kind::breakpoint});
            _table.on_selection_change.connect(
                [this](const std::vector<native::table_row_id> &) {
                    ++_table_selection_events;
                    return false;
                });
            _table.on_sort_request.connect(
                [this](native::table_sort) {
                    ++_sort_events;
                    return false;
                });
            _table.on_group_expand.connect(
                [this](native::table_group_id, bool) {
                    ++_group_events;
                    return false;
                });
            _code.on_text_change.connect([this] {
                ++_code_change_events;
                return false;
            });
            _code.on_gutter_click.connect([this](int line) {
                _gutter_line = line;
                return false;
            });
            _code.on_complete.connect(
                [this](native::completion_item item) {
                    if (item.insert == "return")
                        ++_completion_events;
                    return false;
                });
            on_wnd_create.connect(this, &collection_window::on_create);
        }

    private:
        std::shared_ptr<const native::img> _image;
        native::icon_view _first;
        native::icon_view _second;
        native::button _command;
        native::accordion _sections;
        native::list _list;
        native::tree_view _tree;
        native::table_store _table_store;
        runtime_virtual_model _virtual_model;
        native::table_view _table;
        native::code_edit _code;
        native::table_view _virtual_table;
        native::combo_box _choice;
        native::combo_box _editable;
        native::list _tab_first;
        native::list _tab_second;
        native::tab_view _tabs;
        int _expansion_events = 0;
        int _selection_events = 0;
        int _activation_events = 0;
        int _tree_selection_events = 0;
        int _tree_expansion_events = 0;
        int _tree_activation_events = 0;
        int _table_selection_events = 0;
        int _sort_events = 0;
        int _group_events = 0;
        int _code_change_events = 0;
        int _completion_events = 0;
        int _gutter_line = -1;

        std::vector<native::icon_view_item> make_items(
            const std::string &prefix) {
            std::vector<native::icon_view_item> items;
            for (std::uint64_t id = 1; id <= 10; ++id) {
                items.push_back({prefix + " " + std::to_string(id),
                                 _image,
                                 id,
                                 true});
            }
            return items;
        }

        std::vector<native::table_store_row> make_table_rows() {
            std::vector<native::table_store_row> rows;
            for (std::uint64_t id = 1; id <= 6; ++id) {
                rows.push_back(
                    {id,
                     {{1,
                       {"Item " + std::to_string(id), _image.get()}},
                      {2,
                       {id <= 3 ? "Document" : "Image", nullptr}},
                      {3,
                       {std::to_string(id * 8) + " KB", nullptr}}}});
            }
            return rows;
        }

        std::vector<std::string> make_list_items() {
            std::vector<std::string> items;
            for (int index = 1; index <= 30; ++index)
                items.push_back("List item " + std::to_string(index));
            return items;
        }

        std::vector<native::tree_view_item> make_tree_items() {
            return {
                {"Root",
                 _image,
                 100,
                 {{"First", _image, 101},
                  {"Branch",
                   _image,
                   102,
                   {{"Leaf", _image, 103}},
                   false}},
                 true},
                {"Other", _image, 200}};
        }

        bool on_create() {
            _sections.set_parent(this);
            _sections.create();
            _sections.show();
            _list.set_parent(this);
            _list.create();
            _list.show();
            _tree.set_parent(this);
            _tree.create();
            _tree.show();
            _table.set_parent(this);
            _table.create();
            _table.show();
            _code.set_parent(this);
            _code.create();
            _code.show();
            _virtual_table.set_parent(this);
            _virtual_table.create();
            _virtual_table.show();
            for (native::wnd *control : {
                     static_cast<native::wnd *>(&_choice),
                     static_cast<native::wnd *>(&_editable),
                     static_cast<native::wnd *>(&_tabs)}) {
                control->set_parent(this);
                control->create();
                control->show();
            }
            native::app::post([this] { run_checks(); });
            return true;
        }

        // Exercise shared divider geometry and peer lifetime on a live view.
        void check_table_dividers() {
            using namespace native;
            table_view table(0, 0, 300, 160);
            table_column first{1, "First", 100};
            first.min_width = 60;
            first.max_width = 180;
            first.sortable = true;
            table_column hidden{2, "Hidden", 50};
            hidden.visible = false;
            table_column last{3, "Last", 100};
            table.set_columns({first, hidden, last})
                .set_fill_last_column(false)
                .set_data_mode(table_data_mode::virtualized);
            table.set_parent(this);
            table.create();
            table.show();
            table.set_cursor(mouse_cursor::crosshair);
            int resized = 0, sorted = 0;
            table.on_column_resize.connect([&](table_column_id id, dim width) {
                ++resized;
                expect(id == 1 && table.get_columns()[0].width == width,
                       "resize updates the semantic cache before notifying");
                return true;
            });
            table.on_sort_request.connect([&](table_sort) {
                ++sorted;
                return true;
            });
            expect(detail::begin_table_column_drag(table, {100, 5}),
                   "visible divider starts a drag");
            detail::move_table_column_drag(table, {150, 5});
            expect(table.get_columns()[0].width == 150 && resized == 1,
                   "divider moves continuously without sorting");
            detail::move_table_column_drag(table, {100, 5});
            expect(table.get_columns()[0].width == 100 && resized == 2,
                   "dragging back restores the starting width");
            expect(detail::end_table_column_drag(table, {100, 5}) &&
                       resized == 2 && sorted == 0 &&
                       table.get_cursor() == mouse_cursor::crosshair,
                   "release is consumed once and restores the cursor");
            detail::begin_table_column_drag(table, {100, 5});
            detail::move_table_column_drag(table, {-500, 200});
            expect(table.get_columns()[0].width == 60,
                   "drag outside the table clamps to the minimum");
            detail::end_table_column_drag(table, {500, 200});
            expect(table.get_columns()[0].width == 180 && resized == 4,
                   "outside release clamps to the maximum");
            int divider_width = 0;
            table.set_columns_resizable(false);
            expect(!detail::table_resize_column_at(table, {180, 5}, divider_width),
                   "table resize flag disables divider gestures");
            table.set_columns_resizable(true);
            first.resizable = false;
            table.set_columns({first, hidden, last});
            expect(!detail::table_resize_column_at(table, {100, 5}, divider_width),
                   "fixed column cannot be resized");
            first.resizable = true;
            table.set_columns({first, hidden, last}).set_header_visible(false);
            expect(!detail::begin_table_column_drag(table, {100, 5}),
                   "hidden headers cannot start a divider gesture");
            table.set_header_visible(true).set_fill_last_column(true);
            int fitted_width = 0;
            expect(detail::table_resize_column_at(table, {299, 5},
                       fitted_width) == 3 && fitted_width == 200,
                   "last divider hit uses its fitted visible width");
            detail::begin_table_column_drag(table, {299, 5});
            detail::end_table_column_drag(table, {299, 5});
            expect(table.get_columns()[2].width == 100,
                   "clicking the fitted divider does not change its width");
            table.set_vertical_scrollbar_policy(scrollbar_policy::always);
            const auto body = detail::table_body_bounds(table,
                theme::create(get_gpx())->defaults());
            expect(detail::table_resize_column_at(table,
                       {static_cast<coord>(body.x2() - 1), 5}, fitted_width) == 3 &&
                       fitted_width == static_cast<int>(body.d.w) - 100,
                   "fitted last divider stays before the native scrollbar strip");
            table.set_vertical_scrollbar_policy(scrollbar_policy::automatic);
            table.set_fill_last_column(false);
            table.set_column_width(1, 180).set_column_width(3, 180);
            table.on_native_scroll(0, 40);
            expect(detail::table_resize_column_at(table, {140, 5},
                       fitted_width) == 1,
                   "divider hit accounts for horizontal scrolling");
            detail::begin_table_column_drag(table, {140, 5});
            table.remove_column(1);
            detail::move_table_column_drag(table, {160, 5});
            expect(detail::end_table_column_drag(table, {160, 5}) && resized == 4,
                   "removing a dragged column safely consumes its release");
            table.set_columns({first, hidden, last});
            table.on_native_scroll(0, 0);
            detail::begin_table_column_drag(table, {100, 5});
            table.on_native_mouse_enter({100, 5});
            table.on_native_mouse_cancel(mouse_cancel_reason::focus_lost);
            expect(!detail::table_column_dragging(table),
                   "pointer cancellation clears the divider gesture");
            detail::begin_table_column_drag(table, {40, 5});
            detail::end_table_column_drag(table, {40, 5});
            expect(sorted == 1 && table.get_sort()->column == 1,
                   "header click sorts on release");
            detail::begin_table_column_drag(table, {40, 5});
            detail::move_table_column_drag(table, {160, 5});
            detail::end_table_column_drag(table, {160, 5});
            expect(table.get_columns().back().id == 1 && sorted == 1,
                   "header center drag reorders by stable ID without sorting");
            table.set_columns({first, hidden, last});
            table.set_column_width(1, 180).set_column_width(3, 180);
            table.on_native_scroll(0, 60);
            table.on_native_column_resize(1, 60);
            expect(table.get_horizontal_scroll_offset() == 0,
                   "shrinking below the viewport clamps horizontal scroll");
            table.set_columns({first, hidden, last});
            table.on_column_resize.connect([&](table_column_id, dim) {
                table.destroy();
                return true;
            });
            detail::begin_table_column_drag(table, {100, 5});
            detail::move_table_column_drag(table, {130, 5});
            expect(!table.get_created(),
                   "resize callback may destroy its table safely");
        }

        void run_checks() {
            try {
#if defined(__HAIKU__)
                check_haiku_views();
#endif
                check_table_dividers();
                for (auto side : {native::tab_placement::top,
                                  native::tab_placement::bottom,
                                  native::tab_placement::left,
                                  native::tab_placement::right}) {
                    _tabs.set_tab_placement(side);
                    _tabs.set_selected_index(1);
                    expect(_tab_second.get_created(),
                           "every tab edge retains a live selected page");
                    _tabs.set_selected_index(0);
                }
                expect(_sections.get_created() && _first.get_created() &&
                           !_second.get_created(),
                       "accordion creates only its expanded body");
                expect(_tree.get_created() &&
                           _tree.get_visible_item_count() == 4 &&
                           _tree_selection_events == 0 &&
                           _tree_expansion_events == 0,
                       "tree applies its hierarchy without signals");
                expect(_list.get_created() &&
                           _list.get_items().size() == 30,
                       "overflowing native list creates and retains "
                       "its items");
                expect(_first.get_selected_index() == 1 &&
                           _selection_events == 0,
                       "pre-create icon state applies without a signal");
                expect(_table.get_created() &&
                           _table.get_selected_rows() ==
                               std::vector<native::table_row_id>{2} &&
                           _table_selection_events == 0,
                       "pre-create table model and selection apply "
                       "without a signal");
                expect(_virtual_table.get_created() &&
                           _virtual_table.get_display_row_count() ==
                               1000000,
                       "virtual backend creates without materializing "
                       "one million rows");
                expect(_code.get_created() &&
                           _code.line_count() == 4 &&
                           _code.markers().size() == 1,
                       "source editor applies pre-create document and "
                       "marker state");
                _code.go_to_offset(0);
                expect(_code.on_native_text_input("// ") &&
                           _code.get_text().rfind("// ", 0) == 0 &&
                           _code_change_events == 1,
                       "live source editor accepts backend text input");
                _code.show_completion(
                    {{"return", "return", "keyword"}});
                expect(_code.on_native_key(
                           native::code_edit_key::enter) &&
                           _completion_events == 1,
                       "live source editor accepts completion from "
                       "the keyboard");
                _code.on_mouse_click.emit(native::mouse_event(
                    native::mouse_button::left,
                    native::mouse_action::press,
                    native::point(2, 1)));
                expect(_gutter_line == 0,
                       "live source editor reports gutter clicks");
                const std::size_t ids_before =
                    _virtual_model.id_requests;
                native::table_search indexed;
                indexed.text = "indexed";
                indexed.match = native::table_search_match::exact;
                expect(_virtual_table.find_and_reveal(indexed) &&
                           _virtual_table.get_selected_rows() ==
                               std::vector<native::table_row_id>{900001} &&
                           _virtual_model.find_requests == 1 &&
                           _virtual_model.id_requests - ids_before < 1000,
                       "live indexed reveal avoids a million-row ID "
                       "scan");

                _table.on_native_selection({4, 5});
                _table.on_native_sort_request(1);
                _table.on_native_group_expand(200, false);
                expect(_table.get_selected_rows() ==
                           std::vector<native::table_row_id>{4, 5} &&
                           _table_selection_events == 1 &&
                           _sort_events == 1 && _group_events == 1 &&
                           !_table.get_group_expanded(200),
                       "table user selection, sorting, and grouping "
                       "each emit once");
                native::table_search query;
                query.text = "Item 5";
                query.match = native::table_search_match::substring;
                expect(_table.find_and_reveal(query) &&
                           _table.get_group_expanded(200) &&
                           _table.get_selected_rows() ==
                               std::vector<native::table_row_id>{5},
                       "live table search expands and reveals its row");

                _sections.on_native_toggle(1);
                expect(!_first.get_created() && _second.get_created() &&
                           _sections.get_expanded_index() == 1 &&
                           _expansion_events == 1,
                       "user expansion swaps bodies and emits once");

                _second.on_native_selection(2);
                _second.on_native_activate(2);
                expect(_second.get_selected_index() == 2 &&
                           _selection_events == 1 &&
                           _activation_events == 1,
                       "icon selection and activation each emit once");

                _tree.on_native_selection(102);
                _tree.on_native_expansion(102, true);
                _tree.on_native_activate(103);
                expect(_tree.get_selected_item() == 102 &&
                           _tree.get_visible_item_count() == 5 &&
                           _tree_selection_events == 1 &&
                           _tree_expansion_events == 1 &&
                           _tree_activation_events == 1,
                       "tree selection, disclosure, and activation "
                       "each emit once");
                // Exercise repeated reconstruction: Motif may retain icon
                // and disclosure pixmaps until its relayout work completes.
                for (int cycle = 0; cycle < 4; ++cycle) {
                    _tree.set_presentation(
                        native::tree_view_presentation::three_dimensional);
                    _tree.set_presentation(
                        native::tree_view_presentation::native);
                }
                expect(_tree.get_created() &&
                           _tree.get_selected_item() == 102 &&
                           _tree.get_expanded(102) &&
                           _tree_selection_events == 1 &&
                           _tree_expansion_events == 1,
                       "live tree presentation switching preserves "
                       "state without action signals");

                _sections.on_native_toggle(2);
                expect(!_second.get_created() &&
                           _command.get_created() &&
                           _sections.get_expanded_index() == 2 &&
                           _expansion_events == 2,
                       "accordion accepts an ordinary native body");
                _sections.on_native_toggle(1);
                expect(!_command.get_created() &&
                           _second.get_created() &&
                           _expansion_events == 3,
                       "native and custom bodies swap cleanly");

                _sections.set_dimensions({300, 220});
                const native::rect body =
                    _sections.get_content_bounds(1);
                expect(body.p.x == 1 && body.d.w == 298 &&
                           body.y2() <= 219,
                       "live accordion resize keeps body content inside "
                       "its outer border");
            } catch (const std::exception &error) {
                std::cerr << "FAILED: unexpected exception: "
                          << error.what() << '\n';
                ++failure_count;
            }
            destroy();
        }

#if defined(__HAIKU__)
        // Inspect native state as well as portable caches: ancestor-hidden
        // creation previously left both combo presentations receiving hits.
        void check_haiku_views() {
            BWindow *window = be_app->WindowAt(0);
            const bool locked = window && window->Lock();
            expect(locked, "Haiku test window is lockable");
            if (!locked) return;
            BView *root = window->FindView("native_combo");
            expect(root != nullptr, "Haiku combo has a native host");
            if (root) {
                auto *menu = root->FindView("native_combo_choice");
                auto *text = root->FindView("native_combo_text");
                expect(menu && text && !menu->IsHidden(menu) && text->IsHidden(text),
                       "selection-only combo hides its editor during creation");
                BView *editable = root->NextSibling();
                auto *editor = editable ? editable->FindView("native_combo_text") : nullptr;
                auto *choice = editable ? editable->FindView("native_combo_choice") : nullptr;
                expect(editor && choice && !editor->IsHidden(editor) &&
                           choice->IsHidden(choice),
                       "pre-created editable combo does not overlap a menu field");
            }
            _choice.set_style(native::combo_box_style::editable);
            if (root) {
                auto *menu = root->FindView("native_combo_choice");
                auto *text = dynamic_cast<BTextControl *>(
                    root->FindView("native_combo_text"));
                expect(menu && text && menu->IsHidden(menu) && !text->IsHidden(text),
                       "editable combo exposes only its native editor and button");
                expect(text && text->Target() == root,
                       "native editing messages target the combo host");
                BView *arrow = root->FindView("native_combo_arrow");
                expect(text && arrow && arrow->Parent() == text &&
                           text->Bounds().Contains(arrow->Frame()) &&
                           arrow->Bounds().Width() + 1 <= 14 &&
                           text->TextView()->Frame().right < arrow->Frame().left,
                       "editable arrow stays inside the common text frame");
            }
            _choice.set_style(native::combo_box_style::drop_down_list);

            auto *table = dynamic_cast<BColumnListView *>(window->FindView("native_table"));
            expect(table != nullptr, "materialized tables use the native column list");
            if (table) {
                BRow *group = table->RowAt(0);
                BRow *row = table->RowAt(1, group);
                _table.set_selected_rows({1, 2, 3});
                _table.set_grid_lines(native::table_grid_lines::both);
                expect(table->RowAt(1, group) == row && table->CurrentSelection(),
                    "grid changes preserve native rows and multi-selection state");
                BRect frame;
                expect(table->GetRowRect(row, &frame), "selected native row remains visible");
                const BPoint position(60, (frame.top + frame.bottom) / 2);
                table->ScrollView()->MouseDown(position);
                table->ScrollView()->MouseUp(position);
                expect(_table.get_selected_rows() == std::vector<native::table_row_id>{2},
                    "a plain native click replaces multi-selection after changing grid lines");
                _table.set_selected_rows({2});
                _table.set_grid_lines(native::table_grid_lines::horizontal);
                _table_selection_events = 0;

                // The native title's pixel-copy resize duplicates spanning
                // group labels. Divider messages must bypass that path for
                // the entire drag, including reversals and release.
                BView *title = table->FindView("title_view");
                BColumn *column = table->ColumnAt(0);
                expect(title && title->FilterList() && column,
                    "native table header has a divider input adapter");
                if (title && title->FilterList() && column) {
                    const float initial = column->Width();
                    const BPoint start(std::max(15.0f, table->LatchWidth()) + initial, 8);
                    const auto dispatch = [&](uint32 kind, BPoint point) {
                        BMessage message(kind);
                        message.AddPoint("where", point);
                        message.AddInt32("buttons", B_PRIMARY_MOUSE_BUTTON);
                        BHandler *target = title;
                        for (int32 index = 0; index < title->FilterList()->CountItems(); ++index) {
                            auto *filter = static_cast<BMessageFilter *>(
                                title->FilterList()->ItemAt(index));
                            if (filter->Filter(&message, &target) == B_SKIP_MESSAGE)
                                return true;
                        }
                        return false;
                    };
                    expect(dispatch(B_MOUSE_DOWN, start),
                        "divider press bypasses native pixel-copy tracking");
                    expect(dispatch(B_MOUSE_MOVED, start + BPoint(27, 0)) &&
                        column->Width() == initial + 27 && table->RowAt(0) == group,
                        "drag updates native widths while keeping the grouped rows");
                    expect(dispatch(B_MOUSE_MOVED, start) && column->Width() == initial,
                        "resize reversal redraws from the original width");
                    expect(dispatch(B_MOUSE_UP, start),
                        "release cannot resume native pixel-copy tracking");
                }
            }

            auto *vertical = dynamic_cast<BScrollBar *>(
                window->FindView("native_table_vertical"));
            expect(vertical != nullptr,
                   "virtual tables own a real Haiku scrollbar");
            if (vertical) {
                float minimum = 0, maximum = 0;
                vertical->GetRange(&minimum, &maximum);
                vertical->SetValue(maximum);
                expect(_virtual_table.get_vertical_scroll_row() ==
                           _virtual_table.get_display_row_count() -
                               _virtual_table.get_visible_row_range().count,
                       "native scrollbar reaches the last virtual page");
                vertical->SetValue(minimum);
                expect(_virtual_table.get_vertical_scroll_row() == 0,
                       "native scrollbar returns to the first virtual page");
            }

            BView *list = window->FindView("native_list");
            if (list) {
                const rgb_color color = {17, 29, 43, 255};
                list->SetHighColor(color);
                BRegion before, after;
                list->GetClippingRegion(&before);
                _list.get_gpx().set_clip(native::rect(0, 0, 4, 4))
                    .set_ink(native::rgba(200, 10, 30, 255))
                    .draw_rect(native::rect(0, 0, 4, 4), true);
                list->GetClippingRegion(&after);
                expect(list->HighColor() == color && before.Frame() == after.Frame(),
                       "window graphics preserve native color and clipping");
                expect((list->Flags() & B_FULL_UPDATE_ON_RESIZE) != 0,
                       "resized lists repaint their old trailing borders");
            }
            window->Unlock();
        }
#endif
    };
} // namespace

int program(int, char **) {
    collection_window window;
    const int result = native::app::run(window);
    return result == 0 && failure_count == 0 ? 0 : 1;
}
