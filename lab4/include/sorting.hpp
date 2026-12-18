#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab4 {

// ---------------------------------------------------------------------------
// Library sort (gapped insertion sort).
//
// Sorts the range [first, last) by inserting every element into a sparse
// "gapped" buffer whose capacity is twice the element count. The occupied
// slots always hold the already-inserted elements in sorted order; a new
// element is placed at its upper-bound position and the run of larger
// elements is shifted by one slot into the nearest free slot. When no free
// slot is reachable, the stored elements are re-spread evenly (rebalanced),
// which keeps runs short and shifting cheap.
// Works on arrays, std::vector and any random-access range, for elements of
// any copyable type, ordered by a comparator (defaults to operator<).
// ---------------------------------------------------------------------------

template <typename RandomIt, typename Compare = std::less<>>
void library_sort(RandomIt first, RandomIt last, Compare comp = Compare()) {
    static_assert(std::is_base_of_v<std::random_access_iterator_tag,
          typename std::iterator_traits<RandomIt>::iterator_category>,
          "library_sort requires a random-access iterator");
    const std::size_t count = static_cast<std::size_t>(last - first);
    if (count < 2) {
        return;
    }

    using T = typename std::iterator_traits<RandomIt>::value_type;

    const std::size_t capacity = 2 * count;
    std::vector<T> buffer(capacity);
    std::vector<bool> occupied(capacity, false);

    auto occupied_slots = [&occupied, capacity]() {
        std::vector<std::size_t> slots;
        for (std::size_t i = 0; i < capacity; ++i) {
            if (occupied[i]) {
                slots.push_back(i);
            }
        }
        return slots;
    };

    // Re-spread the sorted elements evenly across the buffer: one element,
    // one free slot, so gaps are available around every element again.
    auto rebalance = [&]() {
        std::vector<T> values;
        for (std::size_t i = 0; i < capacity; ++i) {
            if (occupied[i]) {
                values.push_back(std::move(buffer[i]));
            }
        }
        std::fill(occupied.begin(), occupied.end(), false);
        const std::size_t stored = values.size();
        for (std::size_t i = 0; i < stored; ++i) {
            const std::size_t slot = ((2 * i + 1) * capacity) / (2 * stored);
            buffer[slot] = std::move(values[i]);
            occupied[slot] = true;
        }
    };

    // Inserts one element; returns false when no free slot could be reached
    // (the caller then rebalances and retries).
    auto try_insert = [&](const T& value) -> bool {
        const std::vector<std::size_t> slots = occupied_slots();
        if (slots.empty()) {
            const std::size_t middle = capacity / 2;
            buffer[middle] = value;
            occupied[middle] = true;
            return true;
        }
        // Insertion point: first occupied slot whose value is not less than
        // 'value' (upper bound, so equal elements keep their original order).
        std::size_t low = 0;
        std::size_t high = slots.size();
        while (low < high) {
            const std::size_t mid = low + (high - low) / 2;
            if (comp(buffer[slots[mid]], value)) {
                low = mid + 1;
            } else {
                high = mid;
            }
        }
        std::size_t boundary = 0;
        if (low == slots.size()) {
            boundary = slots.back() + 1;  // largest so far: after the last
        } else {
            boundary = slots[low];        // right before the first larger one
        }
        // Free slot at or right of the boundary: shift that run right.
        std::size_t free_slot = boundary;
        while (free_slot < capacity && occupied[free_slot]) {
            ++free_slot;
        }
        if (free_slot < capacity) {
            for (std::size_t s = free_slot; s > boundary; --s) {
                buffer[s] = std::move(buffer[s - 1]);
                occupied[s] = true;
                occupied[s - 1] = false;
            }
            buffer[boundary] = value;
            occupied[boundary] = true;
            return true;
        }
        // Buffer end reached on the right: shift the smaller elements left.
        std::size_t gap = boundary;
        while (gap > 0 && occupied[gap - 1]) {
            --gap;
        }
        if (gap == 0) {
            return false;
        }
        for (std::size_t s = gap; s + 1 < boundary; ++s) {
            buffer[s] = std::move(buffer[s + 1]);
            occupied[s] = occupied[s + 1];
        }
        occupied[boundary - 1] = false;
        buffer[boundary - 1] = value;
        occupied[boundary - 1] = true;
        return true;
    };

    for (RandomIt it = first; it != last; ++it) {
        bool placed = false;
        for (int attempt = 0; attempt < 4 && !placed; ++attempt) {
            placed = try_insert(*it);
            if (!placed) {
                rebalance();
            }
        }
    }

    // Write the sorted elements back into the original range.
    std::size_t out = 0;
    for (std::size_t i = 0; i < capacity && out < count; ++i) {
        if (occupied[i]) {
            *(first + static_cast<std::ptrdiff_t>(out)) = std::move(buffer[i]);
            ++out;
        }
    }
}

template <typename Container, typename Compare = std::less<>>
void library_sort(Container& container, Compare comp = Compare()) {
    library_sort(std::begin(container), std::end(container), comp);
}

}  // namespace lab4
