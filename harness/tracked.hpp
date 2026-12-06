#pragma once

#include <cstddef>

namespace dsa_test {

// A small value type for observing copy/move behaviour in container exercises.
struct Tracked {
    struct Counts {
        std::size_t default_constructed;
        std::size_t value_constructed;
        std::size_t copied;
        std::size_t moved;
        std::size_t copy_assigned;
        std::size_t move_assigned;
        std::size_t destroyed;

        constexpr Counts() noexcept
            : default_constructed(0), value_constructed(0), copied(0), moved(0),
              copy_assigned(0), move_assigned(0), destroyed(0) {}
    };

    inline static Counts counts{};
    int value = 0;

    Tracked() { ++counts.default_constructed; }
    explicit Tracked(int v) : value(v) { ++counts.value_constructed; }
    Tracked(const Tracked& other) : value(other.value) { ++counts.copied; }
    Tracked(Tracked&& other) noexcept : value(other.value) {
        other.value = moved_from_value;
        ++counts.moved;
    }
    Tracked& operator=(const Tracked& other) {
        value = other.value;
        ++counts.copy_assigned;
        return *this;
    }
    Tracked& operator=(Tracked&& other) noexcept {
        value = other.value;
        other.value = moved_from_value;
        ++counts.move_assigned;
        return *this;
    }
    ~Tracked() { ++counts.destroyed; }

    static constexpr int moved_from_value = -1;
    static void reset_counts() noexcept { counts = {}; }
};

}  // namespace dsa_test
