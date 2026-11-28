//
// Checks actual Vision sorting, stable identities and virtual search across
// every header direction without creating a million stored rows.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "../src/vision_table_models.h"
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
    void expect(bool condition, const char *message) {
        if (!condition) throw std::runtime_error(message);
    }

    void verify_virtual() {
        vision::million_row_model model;
        int changes = 0;
        model.on_change.connect([&](const native::table_model_change &) { ++changes; return true; });
        for (native::table_column_id column = 1; column <= 4; ++column) {
            for (const auto direction : {native::sort_direction::ascending,
                                         native::sort_direction::descending}) {
                model.sort({column, direction});
                std::vector<bool> seen(model.row_count());
                std::uint64_t previous = 0;
                for (std::size_t row = 0; row < model.row_count(); ++row) {
                    const auto id = model.row_id(row);
                    expect(id > 0 && id <= model.row_count(), "Virtual ID in range");
                    expect(!seen[id - 1], "Virtual permutation has no duplicate IDs");
                    seen[id - 1] = true;
                    const auto key = column == 2 ? (id - 1) % 2 :
                        column == 3 ? (id - 1) % 31 : id;
                    if (row) expect(direction == native::sort_direction::ascending
                        ? previous <= key : previous >= key, "Virtual keys ordered");
                    previous = key;
                    if (row % 7919 == 0 || row + 1 == model.row_count()) {
                        native::table_search search;
                        search.text = "Virtual row " + std::to_string(id);
                        search.columns = {1};
                        search.match = native::table_search_match::exact;
                        expect(model.find(search) == row, "Sorted search returns the record rank");
                        search.start_row = row + 1;
                        search.wrap = false;
                        expect(!model.find(search), "Exact search respects start and no-wrap");
                    }
                }
            }
        }
        expect(changes == 8, "Each header direction emits one model reset");
    }

    void verify_store() {
        native::table_store store;
        std::vector<native::table_store_row> rows;
        for (native::table_row_id id = 1; id <= 120; ++id)
            rows.push_back({id, {{1, {"Item " + std::to_string(id), nullptr}}}});
        store.set_rows(std::move(rows));
        store.set_groups({{10, "Documents", 0, 60}, {20, "Images", 60, 60}});
        for (native::table_column_id column = 1; column <= 4; ++column) {
            for (const auto direction : {native::sort_direction::descending,
                                         native::sort_direction::ascending}) {
                vision::sort_table_store(store, {column, direction});
                std::vector<bool> seen(120);
                const auto groups = store.get_groups();
                if (column == 2) expect(groups.front().id ==
                    (direction == native::sort_direction::ascending ? 10 : 20),
                    "Type sort orders groups");
                for (const auto &group : groups) {
                    std::uint64_t previous = 0;
                    for (std::size_t row = group.first_row;
                         row < group.first_row + group.row_count; ++row) {
                        const auto id = store.row_id(row);
                        expect(id > 0 && id <= 120 && !seen[id - 1], "Store IDs unique");
                        seen[id - 1] = true;
                        expect((id <= 60) == (group.id == 10), "Group membership survives sorting");
                        const auto key = column == 3 ? (id % 3 == 0 ? 1 : 0) :
                            column == 2 ? 0 : id;
                        if (row > group.first_row)
                            expect(direction == native::sort_direction::ascending
                                ? previous <= key : previous >= key, "Store keys ordered numerically");
                        previous = key;
                    }
                }
            }
        }
    }
}

int main() {
    try {
        verify_virtual();
        verify_store();
        std::cout << "Vision table UAT model regressions passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
