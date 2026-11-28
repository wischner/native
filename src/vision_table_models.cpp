//
// Implements deterministic numeric/date ordering for Vision's table UAT.
// Stable record IDs survive ascending/descending and grouped permutations.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#include "vision_table_models.h"

#include <algorithm>
#include <charconv>
#include <stdexcept>
#include <string_view>

namespace vision
{
    void sort_table_store(native::table_store &store, native::table_sort sort) {
        if (sort.column < 1 || sort.column > 4)
            throw std::invalid_argument("Unknown demonstration column");
        auto groups = store.get_groups();
        if (groups.empty())
            throw std::invalid_argument("The demonstration requires groups");
        if (sort.column == 2)
            std::sort(groups.begin(), groups.end(), [&](const auto &a, const auto &b) {
                return sort.direction == native::sort_direction::ascending
                    ? a.title < b.title : b.title < a.title;
            });
        std::vector<native::table_store_row> ordered;
        ordered.reserve(store.row_count());
        for (auto &group : groups) {
            const auto first = store.get_rows().begin() + group.first_row;
            std::vector<native::table_store_row> rows(first, first + group.row_count);
            std::sort(rows.begin(), rows.end(), [&](const auto &a, const auto &b) {
                // Today follows Yesterday chronologically. Names and sizes
                // use numeric record values rather than lexical digit order.
                const auto key = [&](const auto &row) -> std::uint64_t {
                    if (sort.column == 3) return row.id % 3 == 0 ? 1 : 0;
                    if (sort.column == 2) return 0;
                    return row.id;
                };
                const auto left = key(a), right = key(b);
                if (left == right) return a.id < b.id;
                return sort.direction == native::sort_direction::ascending
                    ? left < right : right < left;
            });
            group.first_row = ordered.size();
            ordered.insert(ordered.end(), rows.begin(), rows.end());
        }
        store.set_rows(std::move(ordered));
        store.set_groups(std::move(groups));
    }

    std::size_t million_row_model::row_count() const { return 1000000; }

    std::size_t million_row_model::bucket_count(std::size_t bucket,
                                                std::size_t buckets) const {
        return row_count() / buckets + (bucket < row_count() % buckets ? 1 : 0);
    }

    native::table_row_id million_row_model::row_id(std::size_t row) const {
        if (row >= row_count()) throw std::out_of_range("Virtual row index");
        const bool descending = _sort.direction == native::sort_direction::descending;
        if (_sort.column == 1 || _sort.column == 4)
            return descending ? row_count() - row : row + 1;
        const std::size_t buckets = _sort.column == 2 ? 2 : 31;
        for (std::size_t order = 0; order < buckets; ++order) {
            const auto bucket = descending ? buckets - order - 1 : order;
            const auto count = bucket_count(bucket, buckets);
            if (row < count) return bucket + 1 + row * buckets;
            row -= count;
        }
        throw std::logic_error("Invalid virtual rank");
    }

    std::size_t million_row_model::position_of(native::table_row_id id) const {
        const bool descending = _sort.direction == native::sort_direction::descending;
        if (_sort.column == 1 || _sort.column == 4)
            return descending ? row_count() - id : id - 1;
        const std::size_t buckets = _sort.column == 2 ? 2 : 31;
        const auto bucket = (id - 1) % buckets;
        std::size_t position = (id - 1) / buckets;
        for (std::size_t other = 0; other < buckets; ++other)
            if (descending ? other > bucket : other < bucket)
                position += bucket_count(other, buckets);
        return position;
    }

    native::table_cell million_row_model::cell(
        std::size_t row, native::table_column_id column) const {
        const auto id = row_id(row);
        if (column == 1) return {"Virtual row " + std::to_string(id), nullptr};
        if (column == 2) return {(id - 1) % 2 == 0 ? "Generated" : "On demand", nullptr};
        if (column == 3) return {"Day " + std::to_string((id - 1) % 31 + 1), nullptr};
        if (column == 4) return {std::to_string(id) + " B", nullptr};
        return {};
    }

    std::optional<std::size_t> million_row_model::find(
        const native::table_search &query) const {
        constexpr std::string_view prefix = "Virtual row ";
        if (query.match != native::table_search_match::exact ||
            !query.text.starts_with(prefix) ||
            (!query.columns.empty() &&
             std::find(query.columns.begin(), query.columns.end(), 1) == query.columns.end()))
            return native::table_model::find(query);
        native::table_row_id id = 0;
        const char *first = query.text.data() + prefix.size();
        const char *last = query.text.data() + query.text.size();
        const auto parsed = std::from_chars(first, last, id);
        if (parsed.ec != std::errc() || parsed.ptr != last || !id || id > row_count())
            return std::nullopt;
        const auto position = position_of(id);
        return position >= query.start_row || query.wrap
            ? std::optional<std::size_t>(position) : std::nullopt;
    }

    void million_row_model::sort(native::table_sort value) {
        if (value.column < 1 || value.column > 4)
            throw std::invalid_argument("Unknown demonstration column");
        _sort = value;
        on_change.emit({native::table_model_change_kind::reset, 0, row_count()});
    }
}
