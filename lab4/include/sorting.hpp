#pragma once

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
// Sorts the range [first, last) using insertion sort over a sparse "gapped"
// buffer: every element is stored with one empty slot after it, so shifting
// on insertion is amortized cheaper than in plain insertion sort.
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

    // Gapped buffer: one element per (gap + 1) slots, gap = 1, so the buffer
    // always has room for all elements.
    const std::size_t gap = 1;
    std::vector<T> buffer(count * (gap + 1) + gap);
    std::vector<bool> occupied(buffer.size(), false);

    buffer[gap] = *first;
    occupied[gap] = true;
    std::size_t inserted = 1;

    for (RandomIt it = first + 1; it != last; ++it) {
        // Rank of the new element among the already inserted ones.
        std::size_t rank = 0;
        std::size_t seen = 0;
        for (std::size_t i = 0; i < buffer.size() && seen < inserted; ++i) {
            if (occupied[i]) {
                if (!comp(*it, buffer[i])) {
                    ++rank;
                }
                ++seen;
            }
        }

        // Physical slot for the element with this rank.
        std::size_t target = rank * (gap + 1) + gap;
        if (occupied[target]) {
            // Shift the tail right by one slot into the nearest free slot.
            std::size_t shift = target;
            while (occupied[shift]) {
                ++shift;
            }
            while (shift > target) {
                buffer[shift] = buffer[shift - 1];
                occupied[shift] = true;
                occupied[shift - 1] = false;
                --shift;
            }
        }
        buffer[target] = *it;
        occupied[target] = true;
        ++inserted;
    }

    // Write the sorted elements back into the original range.
    std::size_t out = 0;
    for (std::size_t i = 0; i < buffer.size() && out < count; ++i) {
        if (occupied[i]) {
            *(first + static_cast<std::ptrdiff_t>(out)) = buffer[i];
            ++out;
        }
    }
}

template <typename Container, typename Compare = std::less<>>
void library_sort(Container& container, Compare comp = Compare()) {
    library_sort(std::begin(container), std::end(container), comp);
}

}  // namespace lab4
