//
// Implements materialized table_view with Haiku's ColumnListView and
// retains the compact BControlLook-backed host for virtual models.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <algorithm>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

#include <Bitmap.h>
#include <ColumnListView.h>
#include <ColumnTypes.h>
#include <Cursor.h>
#include <Font.h>
#include <Message.h>
#include <MessageFilter.h>
#include <String.h>
#include <ScrollBar.h>
#include <View.h>
#include <Window.h>

#include <native.h>

#include "collection_view.h"
#include "table_scrollbars.h"
#include "../../control_render_access.h"
#include "globals.h"

namespace
{
    constexpr uint32 group_change_message = 0x6e746772;
    constexpr uint32 column_resize_message = 0x6e746372;

    // Own divider tracking to avoid the SDK pixel-copy resize path: group
    // labels span columns and must stay fixed while their boundaries move.
    class header_resize_filter final : public BMessageFilter
    {
    public:
        header_resize_filter(BColumnListView &view, native::table_view &owner)
            : BMessageFilter(B_ANY_DELIVERY, B_ANY_SOURCE), _view(view),
              _owner(owner) {}

        filter_result Filter(BMessage *message, BHandler **) override {
            if (message->what == B_MOUSE_DOWN) {
                int32 buttons = 0;
                message->FindInt32("buttons", &buttons);
                if (!(buttons & B_PRIMARY_MOUSE_BUTTON)) return B_DISPATCH_MESSAGE;
                _before = BMessage(column_resize_message);
                _tracking = true;
                _moved = false;
                _sort_field = -1;
                _resize_field = -1;
                message->FindPoint("where", &_start);
                float left = std::max(15.0f, _view.LatchWidth());
                for (int32 index = 0; index < _view.CountColumns(); ++index) {
                    const auto *column = _view.ColumnAt(index);
                    _before.AddInt32("field", column->LogicalFieldNum());
                    _before.AddFloat("width", column->Width());
                    if (!column->IsVisible()) continue;
                    const float right = left + column->Width();
                    const auto field = column->LogicalFieldNum();
                    const auto &columns = _owner.get_columns();
                    if (_owner.get_columns_resizable() && field >= 0 &&
                        static_cast<std::size_t>(field) < columns.size() &&
                        columns[field].resizable && std::abs(_start.x - right) <= 4) {
                        _resize_field = field;
                        _initial_width = column->Width();
                    }
                    if (_start.x > left + 4 && _start.x < right - 4)
                        _sort_field = column->LogicalFieldNum();
                    left = right + 1;
                }
                if (_resize_field >= 0) {
                    auto *title = _view.FindView("title_view");
                    title->SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
                    const BCursor cursor(B_CURSOR_ID_RESIZE_EAST_WEST);
                    title->SetViewCursor(&cursor, true);
                    return B_SKIP_MESSAGE;
                }
            } else if (_tracking && message->what == B_MOUSE_MOVED) {
                BPoint position;
                if (message->FindPoint("where", &position) == B_OK)
                    _moved = _moved || std::abs(position.x - _start.x) >= 5 ||
                        std::abs(position.y - _start.y) >= 5;
                if (_resize_field >= 0) {
                    resize(position);
                    return B_SKIP_MESSAGE;
                }
            } else if (_tracking && message->what == B_MOUSE_UP && _view.Window()) {
                _tracking = false;
                BPoint position;
                if (message->FindPoint("where", &position) == B_OK)
                    _moved = _moved || std::abs(position.x - _start.x) >= 5 ||
                        std::abs(position.y - _start.y) >= 5;
                const bool resized = _resize_field >= 0;
                if (resized) {
                    resize(position);
                    _resize_field = -1;
                    _view.FindView("title_view")->SetViewCursor(B_CURSOR_SYSTEM_DEFAULT, true);
                } else if (!_moved) {
                    _before.AddInt32("sort-field", _sort_field);
                }
                _view.Window()->PostMessage(&_before, &_view);
                _before.MakeEmpty();
                if (resized) return B_SKIP_MESSAGE;
            }
            return B_DISPATCH_MESSAGE;
        }

    private:
        // Redraw from the new widths without copying any old group pixels.
        void resize(BPoint position) {
            float width = std::max(15.0f, _view.LatchWidth());
            for (int32 index = 0; index < _view.CountColumns(); ++index) {
                auto *column = _view.ColumnAt(index);
                if (column->LogicalFieldNum() == _resize_field)
                    column->SetWidth(std::clamp(_initial_width + position.x - _start.x,
                        column->MinWidth(), column->MaxWidth()));
                if (column->IsVisible()) width += column->Width() + 1;
            }
            auto *title = _view.FindView("title_view");
            if (auto *bar = title->ScrollBar(B_HORIZONTAL)) {
                const float visible = title->Bounds().Width();
                bar->SetRange(0, std::max(0.0f, width - visible));
                bar->SetProportion(std::min(1.0f, visible / width));
            }
            title->Invalidate();
            _view.ScrollView()->Invalidate();
        }

        BColumnListView &_view;
        native::table_view &_owner;
        int32 _resize_field = -1;
        float _initial_width = 0;
        BMessage _before;
        BPoint _start;
        int32 _sort_field = -1;
        bool _tracking = false;
        bool _moved = false;
    };

    std::optional<native::table_group> group_for_row(
        native::table_model &model,
        std::size_t row,
        std::size_t *group_index = nullptr);

    class native_table_field final : public BField
    {
    public:
        native_table_field(std::string text,
                           const native::img *image,
            native::table_row_id row,
            std::size_t model_row,
            native::table_group_id group = 0)
            : row(row)
            , model_row(model_row)
            , group(group)
            , _text(std::move(text))
            , _image(image) {}

        const std::string &text() const {
            return _text;
        }

        const native::img *image() const {
            return _image;
        }

        native::table_row_id row;
        std::size_t model_row;
        native::table_group_id group;

    private:
        std::string _text;
        const native::img *_image;
    };

    class native_table_column final : public BTitledColumn
    {
    public:
        native_table_column(native::table_view &owner,
                            const native::table_column &column)
            : BTitledColumn(column.title.c_str(),
                            column.width,
                            column.resizable ? column.min_width : column.width,
                            column.resizable ? column.max_width : column.width,
                            B_ALIGN_LEFT)
            , _owner(owner)
            , _column(column) {}

        void DrawTitle(BRect bounds, BView *target) override {
            auto title = bounds;
            const auto sort = _owner.get_sort();
            const bool sorted = sort && sort->column == _column.id;
            if (sorted) title.right -= 16;
            BTitledColumn::DrawTitle(title, target);
            if (!sorted) return;
            haiku::scoped_gpx_target drawing_target(_owner, target);
            auto &graphics = _owner.get_gpx();
            const native::gpx_state restore(graphics);
            const native::rect arrow(bounds.right - 14,
                bounds.top + (bounds.Height() - 11) / 2, 12, 12);
            graphics.set_clip(arrow);
            auto appearance = native::theme::create(graphics);
            appearance->draw_sort_indicator(arrow,
                sort->direction == native::sort_direction::ascending
                    ? native::sort_indicator_state::ascending
                    : native::sort_indicator_state::descending, {});
        }

        void DrawField(BField *field,
                       BRect bounds,
                       BView *target) override {
            auto *value = dynamic_cast<native_table_field *>(field);
            if (!value || !target || !_owner.get_created())
                return;
            native::rect cell_bounds(
                static_cast<native::coord>(bounds.left),
                static_cast<native::coord>(bounds.top),
                static_cast<native::dim>(
                    std::max<float>(0, bounds.Width() + 1)),
                static_cast<native::dim>(
                    std::max<float>(0, bounds.Height() + 1)));
            native::gpx &graphics = _owner.get_gpx();
            haiku::scoped_gpx_target drawing_target(_owner, target);
            const native::gpx_state restore(graphics);
            graphics.set_clip(cell_bounds);
            auto appearance = native::theme::create(graphics);
            native::theme::state state;
            const auto &selection = _owner.get_selected_rows();
            state.selected = std::find(selection.begin(),
                                       selection.end(),
                                       value->row) != selection.end();
            state.focused = state.selected && target->IsFocus();
            if (value->group != 0) {
                native::table_model *model = _owner.get_model();
                if (model) {
                    auto group = group_for_row(
                        *model, value->model_row);
                    if (group) {
                        // Native outline owns the latch. Paint each field
                        // as a clipped portion of one full-width group row.
                        group->collapsible = false;
                        const BRect viewport = target->Bounds();
                        const float left = std::max(15.0f,
                            haiku::table_view_bindings.object_from_handle(
                                &_owner)->column_view->LatchWidth());
                        native::rect group_bounds(
                            static_cast<native::coord>(left),
                            cell_bounds.p.y,
                            static_cast<native::dim>(std::max(0.0f,
                                viewport.right - left + 1)),
                            cell_bounds.d.h);
                        native::detail::control_render_access::
                            draw_table_group(
                                _owner,
                                graphics,
                                *appearance,
                                *group,
                                group_bounds,
                                state);
                    }
                }
                return;
            }
            native::table_cell cell;
            cell.text = value->text();
            cell.image = value->image();
            native::detail::control_render_access::draw_table_row_background(
                _owner, graphics, *appearance, value->row, value->model_row,
                cell_bounds, state);
            native::detail::control_render_access::draw_table_cell(
                _owner,
                graphics,
                *appearance,
                value->row,
                value->model_row,
                _column,
                cell,
                cell_bounds,
                state);
        }

        int CompareFields(BField *left, BField *right) override {
            auto *first = dynamic_cast<native_table_field *>(left);
            auto *second = dynamic_cast<native_table_field *>(right);
            if (!first || !second)
                return 0;
            return std::strcmp(first->text().c_str(),
                               second->text().c_str());
        }

        bool AcceptsField(const BField *field) const override {
            return dynamic_cast<const native_table_field *>(field) !=
                   nullptr;
        }

    private:
        native::table_view &_owner;
        native::table_column _column;

    };

    class native_data_row : public BRow
    {
    public:
        native_data_row(native::table_row_id id, std::size_t model_row,
                        float height)
            : BRow(height)
            , id(id)
            , model_row(model_row) {}

        native::table_row_id id;
        std::size_t model_row;
    };

    class native_group_row final : public BRow
    {
    public:
        native_group_row(native::table_group_id id,
                         bool collapsible,
                         float height)
            : BRow(height)
            , id(id)
            , collapsible(collapsible) {}

        bool HasLatch() const override {
            return collapsible;
        }

        native::table_group_id id;
        bool collapsible;
    };

    class native_column_list final : public BColumnListView
    {
    public:
        native_column_list(native::table_view &owner,
                           BRect bounds,
                           bool horizontal_scrollbar)
            : BColumnListView(bounds,
                              "native_table",
                              B_FOLLOW_NONE,
                              B_WILL_DRAW | B_FRAME_EVENTS |
                                  B_NAVIGABLE,
                              B_FANCY_BORDER,
                              horizontal_scrollbar)
            , _owner(owner) {
            if (auto *title = FindView("title_view"))
                title->AddFilter(new header_resize_filter(*this, owner));
        }

        void set_suppress(bool suppress) {
            _suppress = suppress;
        }

        // Grid/stripe changes alter painting, not rows. Keep native focus,
        // shift anchors and selection links alive when these flags change.
        bool refresh_paint_flags() {
            const auto grid = _owner.get_grid_lines();
            const bool alternating = _owner.get_alternating_rows();
            const bool changed = _paint_configured &&
                (grid != _grid || alternating != _alternating);
            _grid = grid; _alternating = alternating; _paint_configured = true;
            if (changed) { Invalidate(); ScrollView()->Invalidate(); }
            return changed;
        }

        // Column widths exclude their one-pixel dividers and the outline
        // margin; neither those nor the native scrollbar is data space.
        void fit_last_column() {
            if (!_owner.get_fill_last_column() || !ScrollView()) return;
            BColumn *last = nullptr;
            float preceding = std::max(15.0f, LatchWidth());
            for (int32 index = 0; index < CountColumns(); ++index) {
                BColumn *column = ColumnAt(index);
                if (!column || !column->IsVisible()) continue;
                if (last) preceding += last->Width() + 1;
                last = column;
            }
            if (last) {
                const auto &columns = _owner.get_columns();
                const float requested = columns[last->LogicalFieldNum()].width;
                last->SetWidth(std::max(requested,
                    ScrollView()->Bounds().Width() - preceding));
            }
        }

        void FrameResized(float width, float height) override {
            BColumnListView::FrameResized(width, height);
            fit_last_column();
        }

        void DrawLatch(BView *target, BRect frame,
                       LatchType type, BRow *row) override {
            target->PushState();
            if (dynamic_cast<native_group_row *>(row)) {
                target->SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
                target->FillRect(frame);
            } else if (auto *data = dynamic_cast<native_data_row *>(row)) {
                haiku::scoped_gpx_target drawing_target(_owner, target);
                auto &graphics = _owner.get_gpx();
                const native::gpx_state restore(graphics);
                const native::rect gutter(0,
                    static_cast<native::coord>(frame.top),
                    static_cast<native::dim>(frame.right + 1),
                    static_cast<native::dim>(frame.Height() + 1));
                graphics.set_clip(gutter);
                auto appearance = native::theme::create(graphics);
                native::theme::state state;
                const auto selected = _owner.get_selected_rows();
                state.selected = std::find(selected.begin(), selected.end(),
                    data->id) != selected.end();
                native::detail::control_render_access::draw_table_row_background(
                    _owner, graphics, *appearance, data->id, data->model_row,
                    gutter, state);
            }
            BColumnListView::DrawLatch(target, frame, type, row);
            const auto grid = _owner.get_grid_lines();
            if (grid == native::table_grid_lines::horizontal ||
                grid == native::table_grid_lines::both) {
                auto appearance = native::theme::create(_owner.get_gpx());
                const auto color = appearance->get_separator_color();
                target->SetHighColor({color.r, color.g, color.b, color.a});
                target->StrokeLine(BPoint(0, frame.bottom), frame.RightBottom());
            }
            target->PopState();
        }

        void SelectionChanged() override {
            BColumnListView::SelectionChanged();
            if (_suppress || !_owner.get_created())
                return;
            std::vector<native::table_row_id> rows;
            BRow *selected = nullptr;
            while ((selected = CurrentSelection(selected))) {
                if (auto *row =
                        dynamic_cast<native_data_row *>(selected)) {
                    rows.push_back(row->id);
                }
            }
            _owner.on_native_selection(rows);
        }

        void ItemInvoked() override {
            BColumnListView::ItemInvoked();
            if (_suppress || !_owner.get_created())
                return;
            if (auto *row =
                    dynamic_cast<native_data_row *>(FocusRow())) {
                _owner.on_native_activate(row->id);
            }
        }

        void ExpandOrCollapse(BRow *row, bool expand) override {
            auto *group = dynamic_cast<native_group_row *>(row);
            if (group && !group->collapsible && !_suppress)
                return;
            BColumnListView::ExpandOrCollapse(row, expand);
            if (!group || _suppress || !_owner.get_created())
                return;
            BMessage message(group_change_message);
            message.AddUInt64("group", group->id);
            message.AddBool("expanded", expand);
            Window()->PostMessage(&message, this);
        }

        void MessageReceived(BMessage *message) override {
            if (message->what == column_resize_message) {
                if (_suppress) return;
                std::vector<std::pair<native::table_column_id, native::dim>> changes;
                for (int32 index = 0; index < CountColumns(); ++index) {
                    const auto *column = ColumnAt(index);
                    const int32 field = column->LogicalFieldNum();
                    int32 saved_field = -1;
                    float before = column->Width();
                    for (int32 saved = 0;
                         message->FindInt32("field", saved, &saved_field) == B_OK;
                         ++saved) {
                        if (saved_field == field) {
                            message->FindFloat("width", saved, &before);
                            break;
                        }
                    }
                    const auto &columns = _owner.get_columns();
                    if (column->Width() != before && field >= 0 &&
                        static_cast<std::size_t>(field) < columns.size())
                        changes.emplace_back(columns[field].id,
                            static_cast<native::dim>(std::clamp<float>(
                                column->Width(), 0, 65535)));
                }
                int32 sort_field = -1;
                message->FindInt32("sort-field", &sort_field);
                const auto columns = _owner.get_columns();
                const auto sort_id = sort_field >= 0 &&
                    static_cast<std::size_t>(sort_field) < columns.size()
                    ? columns[sort_field].id : 0;
                std::vector<native::table_column_id> order;
                for (int32 index = 0; index < CountColumns(); ++index) {
                    const auto field = ColumnAt(index)->LogicalFieldNum();
                    if (field >= 0 && static_cast<std::size_t>(field) < columns.size())
                        order.push_back(columns[field].id);
                }
                const native::detail::window_guard guard(_owner);
                for (const auto &[id, width] : changes) {
                    _owner.on_native_column_resize(id, width);
                    if (!guard.alive()) return;
                }
                ScrollView()->Invalidate();
                bool reordered = false;
                for (std::size_t index = 0; index < order.size(); ++index) {
                    if (_owner.get_columns()[index].id == order[index]) continue;
                    reordered = true;
                    _owner.on_native_column_move(order[index], index);
                    if (!guard.alive()) return;
                }
                if (reordered) {
                    // Rebind logical field numbers after the native drag ends.
                    _owner.set_columns(_owner.get_columns());
                } else if (changes.empty() && sort_id) {
                    _owner.on_native_sort_request(sort_id);
                }
                return;
            }
            if (message && message->what == group_change_message) {
                std::uint64_t group = 0;
                bool expanded = false;
                if (message->FindUInt64("group", &group) == B_OK &&
                    message->FindBool("expanded", &expanded) == B_OK) {
                    _owner.on_native_group_expand(group, expanded);
                }
                return;
            }
            BColumnListView::MessageReceived(message);
        }

        void KeyDown(const char *bytes, int32 count) override {
            if (bytes && count > 0 &&
                static_cast<unsigned char>(bytes[0]) >= 0x20 &&
                bytes[0] != '+' &&
                (modifiers() & (B_COMMAND_KEY | B_CONTROL_KEY)) == 0) {
                _owner.on_native_type_text(
                    std::string(bytes,
                                static_cast<std::size_t>(count)));
                return;
            }
            BColumnListView::KeyDown(bytes, count);
        }

    private:
        native::table_view &_owner;
        bool _paint_configured = false, _alternating = false;
        native::table_grid_lines _grid = native::table_grid_lines::none;
        bool _suppress = false;
    };

    haiku::haiku_collection &binding_for(native::table_view &table) {
        auto *binding = haiku::table_view_bindings.object_from_handle(
            &table);
        if (!binding || !binding->view)
            throw std::runtime_error(
                "Haiku: missing table_view binding.");
        return *binding;
    }

    template <typename function_type>
    void with_locked_view(BView *view, function_type &&function) {
        BWindow *window = view ? view->Window() : nullptr;
        const bool locked = window && window->IsLocked();
        if (window && (locked || window->Lock())) {
            function();
            if (!locked)
                window->Unlock();
        }
    }

    std::optional<native::table_group> group_for_row(
        native::table_model &model,
        std::size_t row,
        std::size_t *group_index) {
        for (std::size_t index = 0;
             index < model.group_count(); ++index) {
            const native::table_group group = model.group(index);
            if (row >= group.first_row &&
                row < group.first_row + group.row_count) {
                if (group_index)
                    *group_index = index;
                return group;
            }
        }
        return std::nullopt;
    }

    void clear_rows(haiku::haiku_collection &binding) {
        if (binding.column_view)
            binding.column_view->Clear();
        binding.rows.clear();
        binding.row_ids.clear();
        binding.group_rows.clear();
        binding.group_ids.clear();
    }

    void clear_columns(BColumnListView &view) {
        while (view.CountColumns() > 0) {
            BColumn *column = view.ColumnAt(0);
            view.RemoveColumn(column);
            delete column;
        }
    }

    void rebuild_native(native::table_view &table) {
        auto &binding = binding_for(table);
        native_column_list &view = *static_cast<native_column_list *>(
            binding.column_view);
        with_locked_view(&view, [&] {
            view.set_suppress(true);
            clear_rows(binding);
            clear_columns(view);
            column_flags flags = B_ALLOW_COLUMN_NONE;
            if (table.get_columns_reorderable()) {
                flags = static_cast<column_flags>(
                    flags | B_ALLOW_COLUMN_MOVE);
            }
            if (table.get_columns_resizable()) {
                flags = static_cast<column_flags>(
                    flags | B_ALLOW_COLUMN_RESIZE);
            }
            if (table.get_column_visibility_menu_enabled()) {
                flags = static_cast<column_flags>(
                    flags | B_ALLOW_COLUMN_POPUP);
            }
            view.SetColumnFlags(flags);
            view.SetSelectionMode(
                table.get_selection_mode() ==
                        native::table_selection_mode::single
                    ? B_SINGLE_SELECTION_LIST
                    : B_MULTIPLE_SELECTION_LIST);
            view.SetSortingEnabled(false);
            const auto &columns = table.get_columns();
            for (std::size_t index = 0;
                 index < columns.size(); ++index) {
                auto *column = new native_table_column(
                    table, columns[index]);
                column->SetShowHeading(table.get_header_visible());
                view.AddColumn(column, static_cast<int32>(index));
                view.SetColumnVisible(column, columns[index].visible);
            }
            view.fit_last_column();

            native::table_model *model = table.get_model();
            if (!model) {
                view.set_suppress(false);
                return;
            }
            const float row_height = static_cast<float>(
                table.get_row_height().value_or(
                    native::theme::create(table.get_gpx())->defaults().table_row_height)
                - 1);
            for (std::size_t index = 0;
                 index < model->group_count(); ++index) {
                const native::table_group group = model->group(index);
                auto *row = new native_group_row(
                    group.id, group.collapsible, row_height);
                for (std::size_t column = 0; column < columns.size(); ++column) {
                    row->SetField(new native_table_field(
                                      group.title,
                                      nullptr,
                                      native::invalid_table_row_id,
                                      group.first_row,
                                      group.id),
                                  static_cast<int32>(column));
                }
                view.AddRow(row);
                binding.group_rows.push_back(row);
                binding.group_ids.push_back(group.id);
            }
            for (std::size_t row_index = 0;
                 row_index < model->row_count(); ++row_index) {
                auto *row = new native_data_row(
                    model->row_id(row_index), row_index, row_height);
                for (std::size_t column = 0;
                     column < columns.size(); ++column) {
                    const native::table_cell cell = model->cell(
                        row_index, columns[column].id);
                    row->SetField(new native_table_field(
                                      cell.text,
                                      cell.image,
                                      row->id,
                                      row_index),
                                  static_cast<int32>(column));
                }
                std::size_t group_index = 0;
                const auto group = group_for_row(
                    *model, row_index, &group_index);
                view.AddRow(row,
                            group
                                ? binding.group_rows[group_index]
                                : nullptr);
                binding.rows.push_back(row);
                binding.row_ids.push_back(row->id);
            }
            for (std::size_t index = 0;
                 index < binding.group_rows.size(); ++index) {
                view.ExpandOrCollapse(
                    binding.group_rows[index],
                    table.get_group_expanded(
                        binding.group_ids[index]));
            }
            view.set_suppress(false);
        });
    }

    BView *create_native_table(native::table_view &table,
                               haiku::haiku_collection &binding) {
        BView *parent = haiku::parent_view(table.get_parent(), &table);
        BWindow *window = parent ? parent->Window() : nullptr;
        if (!parent || !window)
            throw std::runtime_error(
                "Haiku: table_view requires a created parent.");
        const native::rect bounds = table.get_bounds();
        const bool locked = window->IsLocked();
        if (!locked && !window->Lock())
            throw std::runtime_error(
                "Haiku: failed to lock table_view parent.");
        auto *view = new native_column_list(
            table,
            BRect(bounds.p.x,
                  bounds.p.y,
                  bounds.x2() - 1,
                  bounds.y2() - 1),
            table.get_horizontal_scrollbar_policy() !=
                native::scrollbar_policy::never);
        view->SetViewUIColor(B_CONTROL_BACKGROUND_COLOR);
        view->SetLowUIColor(B_CONTROL_BACKGROUND_COLOR);
        view->SetBackgroundColor(ui_color(B_LIST_BACKGROUND_COLOR));
        view->Hide();
        parent->AddChild(view);
        if (!locked)
            window->Unlock();
        binding.column_view = view;
        return view;
    }
} // namespace

namespace native
{
    void table_view::apply_table() {
        auto &binding = binding_for(*this);
        if (binding.native_table) {
            auto &view = *static_cast<native_column_list *>(binding.column_view);
            bool repaint_only = false;
            with_locked_view(&view, [&] { repaint_only = view.refresh_paint_flags(); });
            if (repaint_only) return;
            rebuild_native(*this);
            apply_selection();
        } else
            invalidate();
    }

    void table_view::apply_selection() {
        auto &binding = binding_for(*this);
        if (!binding.native_table) {
            invalidate();
            return;
        }
        auto &view = *static_cast<native_column_list *>(
            binding.column_view);
        with_locked_view(&view, [&] {
            std::vector<table_row_id> selected;
            for (auto *row = view.CurrentSelection(); row; row = view.CurrentSelection(row))
                if (auto *data = dynamic_cast<native_data_row *>(row)) selected.push_back(data->id);
            auto expected = _selection;
            std::sort(selected.begin(), selected.end());
            std::sort(expected.begin(), expected.end());
            if (selected == expected) return;
            view.set_suppress(true);
            view.DeselectAll();
            for (table_row_id id : _selection) {
                const auto found = std::find(binding.row_ids.begin(),
                                             binding.row_ids.end(),
                                             id);
                if (found != binding.row_ids.end()) {
                    view.AddToSelection(binding.rows[
                        static_cast<std::size_t>(
                            found - binding.row_ids.begin())]);
                }
            }
            view.set_suppress(false);
        });
    }

    void table_view::apply_scroll() {
        auto &binding = binding_for(*this);
        if (!binding.native_table ||
            _vertical_row >= get_display_row_count()) {
            invalidate();
            return;
        }
        const table_display_row display =
            get_display_row(_vertical_row);
        BRow *row = nullptr;
        if (display.group) {
            const auto found = std::find(
                binding.group_ids.begin(),
                binding.group_ids.end(),
                display.group_id);
            if (found != binding.group_ids.end()) {
                row = binding.group_rows[static_cast<std::size_t>(
                    found - binding.group_ids.begin())];
            }
        } else if (_model) {
            const table_row_id id = _model->row_id(display.model_row);
            const auto found = std::find(binding.row_ids.begin(),
                                         binding.row_ids.end(),
                                         id);
            if (found != binding.row_ids.end()) {
                row = binding.rows[static_cast<std::size_t>(
                    found - binding.row_ids.begin())];
            }
        }
        if (row) {
            with_locked_view(binding.column_view, [&] {
                binding.column_view->ScrollTo(row);
            });
        }
    }

    void table_view::create_native() {
        auto *self = this;
        auto *binding = new haiku::haiku_collection();
        binding->native_table =
            _data_mode == table_data_mode::materialized;
        if (binding->native_table) {
            binding->view = create_native_table(*self, *binding);
        } else {
            binding->view = haiku::create_collection_view(*self);
        }
        haiku::table_view_bindings.register_pair(self, binding);
        self->synchronize_theme_metrics();
        if (!binding->native_table) {
            with_locked_view(binding->view, [&] {
                haiku::create_table_scrollbars(*self);
            });
        }
        if (binding->native_table) {
            with_locked_view(binding->view, [&] {
                static_cast<native_column_list *>(binding->column_view)->refresh_paint_flags();
            });
            rebuild_native(*self);
            self->apply_selection();
            self->apply_scroll();
        }
    }

    void table_view::show_native() {
        auto *binding = haiku::table_view_bindings.object_from_handle(
            this);
        if (!_created || !binding || !binding->view)
            throw std::runtime_error(
                "Haiku: table_view is not created.");
        BWindow *window = binding->view->Window();
        const bool locked = window && window->IsLocked();
        if (window && (locked || window->Lock())) {
            binding->view->Show();
            if (!locked)
                window->Unlock();
        }
    }

    void table_view::destroy_native() {
        if (!_created)
            return;
        auto *self = this;
        auto *binding =
            haiku::table_view_bindings.object_from_handle(self);
        if (binding) {
            if (binding->view) {
                BWindow *window = binding->view->Window();
                const bool locked = window && window->IsLocked();
                if (window && (locked || window->Lock())) {
                    if (binding->native_table)
                        clear_rows(*binding);
                    binding->view->RemoveSelf();
                    delete binding->view;
                    if (!locked)
                        window->Unlock();
                }
            }
            haiku::table_view_bindings.unregister_by_handle(self);
            delete binding;
        }
    }
} // namespace native
