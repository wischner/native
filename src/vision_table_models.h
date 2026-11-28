//
// Declares sortable Vision table data without backend-specific UI state.
// The million-row model computes sorted ranks without allocating rows.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//
#pragma once

#include <native.h>

namespace vision
{
    // Sort the sample store within groups; Type also orders the groups.
    void sort_table_store(native::table_store &store, native::table_sort sort);

    class million_row_model final : public native::table_model
    {
    public:
        // Return the fixed demonstration size without materializing data.
        std::size_t row_count() const override;
        // Map a sorted position to an immutable record identity.
        native::table_row_id row_id(std::size_t row) const override;
        // Generate a cell from its record identity, independently of sorting.
        native::table_cell cell(std::size_t row,
                               native::table_column_id column) const override;
        // Resolve exact record-name searches in bounded time after sorting.
        std::optional<std::size_t> find(const native::table_search &query) const override;
        // Change the order and notify views without retaining row objects.
        void sort(native::table_sort value);
    private:
        native::table_sort _sort{1, native::sort_direction::ascending};
        std::size_t bucket_count(std::size_t bucket, std::size_t buckets) const;
        std::size_t position_of(native::table_row_id id) const;
    };
}
