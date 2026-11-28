//
// Tests backend-independent color, geometry, and signal behavior.
// The executable avoids display access so every hosted backend can run
// it.
//
// MIT License (see: LICENSE)
// Copyright (C) 2026 Tomaz Stih
//

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <native/geometry.h>
#include <native/signal.h>
#include <native/theme.h>
#include <bindings.h>
#include <file_filter_match.h>
#include <message_box_common.h>

namespace
{
    static_assert(std::is_abstract_v<native::theme>,
                  "theme must remain a backend-implemented interface");
    static_assert(std::is_same_v<decltype(native::theme::create(
                                     std::declval<native::gpx &>())),
                                 std::unique_ptr<native::theme>>,
                  "theme factory must return the abstract interface");
    static_assert(native::detail::message_box_button_count(
                      native::message_box_buttons::yes_no_cancel) == 3);
    static_assert(native::detail::message_box_result_for_button(
                      native::message_box_buttons::yes_no, 1) ==
                  native::message_box_result::no);
    static_assert(native::detail::message_box_dismissed_result(
                      native::message_box_buttons::ok_cancel) ==
                  native::message_box_result::cancel);

    int failure_count = 0;

    // Record a failed condition without stopping the remaining tests.
    void expect(bool condition, const std::string &description) {
        if (condition)
            return;

        std::cerr << "FAILED: " << description << '\n';
        ++failure_count;
    }

    // Verify explicit channel packing and unpacking.
    void test_rgba() {
        constexpr std::uint32_t packed = 0x44332211U;
        constexpr native::rgba color(packed);

        expect(color.r == 0x11U, "packed color red channel");
        expect(color.g == 0x22U, "packed color green channel");
        expect(color.b == 0x33U, "packed color blue channel");
        expect(color.a == 0x44U, "packed color alpha channel");
        expect(static_cast<std::uint32_t>(color) == packed,
               "color round trip");
    }

    // Verify line containment and half-open rectangle operations.
    void test_geometry() {
        const native::line extreme(-32768, -32768, 32767, 32766);
        expect(!extreme.contains({-32767, -32766}), "full-range line rejects false collinearity");
        expect(extreme.contains({32767, 32766}), "full-range line includes its endpoint");
        const native::rect wide(30000, 0, 10000, 10);
        expect(wide.x2() == 40000 && wide.contains({32767, 1}), "wide endpoint does not wrap");
        const auto clipped = wide.intersect(native::rect(31000, 1, 20000, 2));
        expect(clipped.p.x == 31000 && clipped.w() == 9000, "wide intersection stays exact");
        expect(!wide.intersect(native::rect(-32768, 0, 1, 1)).w(), "disjoint extremes have empty intersection");
        const native::line diagonal(0, 0, 10, 10);
        expect(diagonal.contains(native::point(5, 5)),
               "line contains a point on its segment");
        expect(!diagonal.contains(native::point(5, 6)),
               "line rejects a non-collinear point");
        expect(!diagonal.contains(native::point(11, 11)),
               "line rejects a collinear point beyond its endpoint");

        const native::rect first(0, 0, 10, 10);
        const native::rect second(5, 4, 10, 8);
        const native::rect overlap = first.intersect(second);
        expect(overlap.p.x == 5, "intersection left coordinate");
        expect(overlap.p.y == 4, "intersection top coordinate");
        expect(overlap.d.w == 5, "intersection width");
        expect(overlap.d.h == 6, "intersection height");
        expect(first.contains(native::point(9, 9)),
               "rectangle includes its final interior point");
        expect(!first.contains(native::point(10, 10)),
               "rectangle excludes its lower-right boundary");
    }

    // Destroying a signal or disconnecting during a callback stops stale delivery.
    void test_signal_lifetime() {
        auto event = std::make_unique<native::signal<>>();
        int calls = 0;
        event->connect([&] { ++calls; return false; });
        event->connect([&] { event.reset(); return false; });
        event->emit();
        expect(calls == 0, "signal deletion skips older callbacks");
        native::signal<> mutable_event;
        int id = 0;
        id = mutable_event.connect([&] {
            mutable_event.disconnect(id);
            ++calls;
            return false;
        });
        mutable_event.emit();
        mutable_event.emit();
        expect(calls == 1, "self-disconnection is safe and effective");
        std::unique_ptr<native::signal<>> initializing;
        initializing = std::make_unique<native::signal<>>(
            [&] { initializing.reset(); });
        auto orphan = initializing->connect_scoped([] { return false; });
        orphan = {};
        expect(!initializing, "scoped connection tolerates initializer deletion");
    }

    // Verify lazy initialization, reverse order, and propagation stops.
    void test_signal() {
        int initialization_count = 0;
        native::signal<int> event([&initialization_count]() {
            ++initialization_count;
        });

        int observed = 0;
        const int first_id = event.connect([&observed](int value) {
            observed += value;
            return false;
        });
        event.connect([&observed](int value) {
            observed += value * 10;
            return true;
        });

        event.emit(2);
        expect(initialization_count == 1, "signal initializes once");
        expect(observed == 20, "signal stops reverse-order dispatch");

        event.disconnect(first_id);
        event.disconnect_all();
        event.emit(2);
        expect(observed == 20, "disconnected signal has no callbacks");

        native::signal<std::string> value_event;
        std::vector<std::string> values;
        value_event.connect([&](std::string value) {
            values.push_back(std::move(value));
            return false;
        });
        value_event.connect([&](std::string value) {
            values.push_back(std::move(value));
            return false;
        });
        value_event.emit("payload");
        expect(values ==
                   std::vector<std::string>({"payload", "payload"}),
               "each by-value subscriber receives the event payload");

        int recursive_initialization_count = 0;
        native::signal<> *initializing_signal = nullptr;
        native::signal<> initialized_event(
            [&recursive_initialization_count, &initializing_signal]() {
                ++recursive_initialization_count;
                initializing_signal->connect([]() { return false; });
            });
        initializing_signal = &initialized_event;
        initialized_event.connect([]() { return false; });
        initialized_event.emit();
        expect(recursive_initialization_count == 1,
               "signal initialization remains non-recursive");

        native::signal<int> scoped_event;
        int scoped_total = 0;
        {
            native::connection scoped = scoped_event.connect_scoped(
                [&scoped_total](int value) {
                    scoped_total += value;
                    return false;
                });
            expect(static_cast<bool>(scoped),
                   "scoped signal connection reports ownership");
            scoped_event.emit(3);
        }
        scoped_event.emit(3);
        expect(scoped_total == 3,
               "scoped signal connection disconnects on destruction");

        native::connection released = scoped_event.connect_scoped(
            [&scoped_total](int value) {
                scoped_total += value;
                return false;
            });
        released.release();
        scoped_event.emit(2);
        expect(scoped_total == 5,
               "released scoped connection remains connected");

        native::connection after_signal;
        {
            native::signal<> short_lived;
            after_signal = short_lived.connect_scoped(
                []() { return false; });
        }
        expect(static_cast<bool>(after_signal),
               "connection safely outlives its signal");
    }

    // Verify replacing either side preserves a bijective binding.
    void test_bindings() {
        int first = 0;
        int second = 0;
        native::bindings<int, int *> registry;

        registry.register_pair(1, &first);
        registry.register_pair(2, &first);
        expect(registry.object_from_handle(1) == nullptr,
               "reusing an object removes its former handle");
        expect(registry.handle_from_object(&first) == 2,
               "reused object retains its current handle");

        registry.register_pair(2, &second);
        expect(registry.handle_from_object(&first) == 0,
               "reusing a handle removes its former object");
        expect(registry.object_from_handle(2) == &second,
               "reused handle retains its current object");
    }

    // Verify portable file filters without a POSIX matching dependency.
    void test_file_filter_match() {
        expect(native::detail::normalize_file_patterns(
            {" *.txt;*.md ; ", "*.txt", "report ?.csv"}) ==
                std::vector<std::string>{"*.txt", "*.md", "report ?.csv"},
            "compound filters split, trim and deduplicate without breaking spaces");
        expect(native::detail::normalize_file_patterns({" ; "}) ==
                std::vector<std::string>{"*"} &&
            native::detail::normalize_file_patterns({"*.*"}) ==
                std::vector<std::string>{"*"},
            "empty and all-files filters include extensionless names");
        const auto masks = native::detail::normalize_file_patterns({"*.txt;*.md"});
        const auto matches = [&](const std::string &name) {
            return std::any_of(masks.begin(), masks.end(), [&](const auto &mask) {
                return native::detail::matches_file_pattern(mask, name);
            });
        };
        expect(matches("notes.txt") && matches("README.md") &&
            !matches("photo.png") && !matches("README"),
            "compound masks admit either extension and reject unrelated files");
        expect(native::detail::matches_file_pattern("*.PNG", "photo.png"),
               "file wildcard matching is case insensitive");
        expect(native::detail::matches_file_pattern("file?.txt",
                                                    "file1.txt"),
               "file wildcard matching accepts one-character wildcards");
        expect(!native::detail::matches_file_pattern("*.txt", "photo.png"),
               "file wildcard matching rejects a different extension");
    }

} // namespace

int main() {
    test_rgba();
    test_geometry();
    test_signal();
    test_signal_lifetime();
    test_bindings();
    test_file_filter_match();
    return failure_count == 0 ? 0 : 1;
}
