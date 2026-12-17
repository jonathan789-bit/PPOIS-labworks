#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <iterator>
#include <limits>
#include <stdexcept>
#include <type_traits>
#include <utility>
#include <vector>

namespace lab4 {

// ---------------------------------------------------------------------------
// Spreadsort.
//
// A hybrid distribution sort: the range is repeatedly split into buckets by
// a chunk of the most significant bits of the sort key, and small buckets
// are finished with std::sort. Purely integer ranges are sorted directly;
// for user-defined types a key extractor functor maps an element to an
// unsigned integer key.
// ---------------------------------------------------------------------------
namespace detail {

constexpr std::size_t kSpreadsortMinBucketSize = 16;
constexpr int kSpreadsortMaxSplitDepth = 64;

template <typename T>
struct DefaultKeyExtractor {
    std::uint64_t operator()(const T& value) const {
        static_assert(std::is_integral_v<T>,
                      "spreadsort without a key extractor requires an "
                      "integral element type; pass an extractor otherwise");
        return static_cast<std::uint64_t>(value) -
               static_cast<std::uint64_t>(std::numeric_limits<T>::min());
    }
};

// Splits [first, last) into buckets by the top bits of the key range and
// recurses. Small ranges fall back to std::sort.
template <typename RandomIt, typename Extractor>
void spreadsortRecursive(RandomIt first, RandomIt last,
                         std::uint64_t minKey, std::uint64_t maxKey,
                         int depth, Extractor extract) {
    const std::size_t count = static_cast<std::size_t>(last - first);
    if (count <= kSpreadsortMinBucketSize || minKey == maxKey || depth <= 0) {
        std::sort(first, last,
                  [&extract](const auto& a, const auto& b) {
                      return extract(a) < extract(b);
                  });
        return;
    }

    const std::uint64_t range = maxKey - minKey;
    // Choose the number of bits to inspect so that the bucket count stays
    // proportional to the element count (classic spreadsort heuristic).
    int bits = 0;
    while ((range >> bits) > count - 1) {
        ++bits;
    }
    std::size_t bucketCount =
        static_cast<std::size_t>((range >> bits) + 1);
    while (bucketCount > count) {
        ++bits;
        bucketCount = static_cast<std::size_t>((range >> bits) + 1);
    }

    // Distribute element positions into buckets by the selected bits.
    std::vector<std::pair<std::size_t, std::uint64_t>> indexed;
    indexed.reserve(count);
    for (RandomIt it = first; it != last; ++it) {
        const std::uint64_t key = extract(*it) - minKey;
        indexed.emplace_back(static_cast<std::size_t>(key >> bits), key);
    }

    // Counting-sort the positions by bucket, then permute the elements.
    std::vector<std::size_t> offsets(bucketCount + 1, 0);
    for (const auto& entry : indexed) {
        ++offsets[entry.first + 1];
    }
    for (std::size_t i = 1; i < offsets.size(); ++i) {
        offsets[i] += offsets[i - 1];
    }
    std::vector<std::size_t> positions(offsets.begin(), offsets.end() - 1);
    std::vector<typename std::iterator_traits<RandomIt>::value_type> ordered;
    ordered.reserve(count);
    for (const auto& entry : indexed) {
        ordered.push_back(std::move(*(first +
            static_cast<std::ptrdiff_t>(positions[entry.first]))));
        ++positions[entry.first];
    }
    for (std::size_t i = 0; i < count; ++i) {
        *(first + static_cast<std::ptrdiff_t>(i)) = std::move(ordered[i]);
    }

    // Track the real key range of every bucket and recurse into it.
    std::vector<std::uint64_t> bucketMin(bucketCount,
        std::numeric_limits<std::uint64_t>::max());
    std::vector<std::uint64_t> bucketMax(bucketCount, 0);
    for (const auto& entry : indexed) {
        const std::size_t bucket = entry.first;
        if (entry.second < bucketMin[bucket]) {
            bucketMin[bucket] = entry.second;
        }
        if (entry.second > bucketMax[bucket]) {
            bucketMax[bucket] = entry.second;
        }
    }
    for (std::size_t b = 0; b < bucketCount; ++b) {
        const std::size_t begin = offsets[b];
        const std::size_t end = offsets[b + 1];
        if (end > begin) {
            spreadsortRecursive(first + static_cast<std::ptrdiff_t>(begin),
                                first + static_cast<std::ptrdiff_t>(end),
                                minKey + bucketMin[b], minKey + bucketMax[b],
                                depth - 1, extract);
        }
    }
}

}  // namespace detail

// Generic spreadsort with an explicit key extractor (elements of any type).
template <typename RandomIt, typename Extractor>
void spreadsort(RandomIt first, RandomIt last, Extractor extract) {
    static_assert(std::is_base_of_v<std::random_access_iterator_tag,
          typename std::iterator_traits<RandomIt>::iterator_category>,
          "spreadsort requires a random-access iterator");
    const std::size_t count = static_cast<std::size_t>(last - first);
    if (count < 2) {
        return;
    }
    std::uint64_t minKey = std::numeric_limits<std::uint64_t>::max();
    std::uint64_t maxKey = 0;
    for (RandomIt it = first; it != last; ++it) {
        const std::uint64_t key = extract(*it);
        if (key < minKey) {
            minKey = key;
        }
        if (key > maxKey) {
            maxKey = key;
        }
    }
    detail::spreadsortRecursive(first, last, minKey, maxKey,
                                detail::kSpreadsortMaxSplitDepth, extract);
}

// Integer spreadsort: the elements themselves are the keys.
template <typename RandomIt>
void spreadsort(RandomIt first, RandomIt last) {
    using T = typename std::iterator_traits<RandomIt>::value_type;
    spreadsort(first, last, detail::DefaultKeyExtractor<T>());
}

template <typename Container, typename Extractor>
void spreadsort(Container& container, Extractor extract) {
    spreadsort(std::begin(container), std::end(container), extract);
}

template <typename Container>
void spreadsort(Container& container) {
    spreadsort(std::begin(container), std::end(container));
}

}  // namespace lab4
