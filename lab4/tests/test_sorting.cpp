#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "sorting.hpp"
#include "spreadsort.hpp"

namespace {

// A user-defined type used to demonstrate generic sorting.
struct Book {
    std::string title;
    int pages = 0;

    bool operator==(const Book& other) const {
        return title == other.title && pages == other.pages;
    }
};

struct ByPages {
    std::uint64_t operator()(const Book& book) const {
        return static_cast<std::uint64_t>(book.pages);
    }
};

bool isSortedByPages(const std::vector<Book>& books) {
    return std::is_sorted(books.begin(), books.end(),
                          [](const Book& a, const Book& b) {
                              return a.pages < b.pages;
                          });
}

std::vector<int> sampleInts() {
    return {5, -3, 12, 0, 7, -3, 12, 1, 9, 4, -8, 2};
}

std::vector<Book> sampleBooks() {
    return {{"Dune", 412}, {"Iliad", 250}, {"Meta", 900}, {"Art", 90}};
}

}  // namespace

// ---------------------------- library sort ---------------------------------

TEST(LibrarySortTest, SortsIntVector) {
    std::vector<int> data = sampleInts();
    lab4::library_sort(data);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
    std::vector<int> expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(data, expected);
}

TEST(LibrarySortTest, SortsStdStringVector) {
    std::vector<std::string> data = {"pear", "apple", "fig", "banana", "apple"};
    lab4::library_sort(data);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
    EXPECT_EQ(data.front(), "apple");
    EXPECT_EQ(data.back(), "pear");
}

TEST(LibrarySortTest, SortsUserDefinedObjects) {
    std::vector<Book> books = sampleBooks();
    lab4::library_sort(books, [](const Book& a, const Book& b) {
        return a.pages < b.pages;
    });
    EXPECT_TRUE(isSortedByPages(books));
}

TEST(LibrarySortTest, SortsRawArray) {
    int array[] = {9, 1, 8, 2, 7, 3};
    lab4::library_sort(std::begin(array), std::end(array));
    EXPECT_TRUE(std::is_sorted(std::begin(array), std::end(array)));
}

TEST(LibrarySortTest, HandlesEmptyAndSingleton) {
    std::vector<int> empty;
    lab4::library_sort(empty);
    EXPECT_TRUE(empty.empty());

    std::vector<int> single = {42};
    lab4::library_sort(single);
    EXPECT_EQ(single, std::vector<int>{42});
}

TEST(LibrarySortTest, HandlesDuplicates) {
    std::vector<int> data = {2, 2, 2, 1, 1, 3};
    lab4::library_sort(data);
    EXPECT_EQ(data, (std::vector<int>{1, 1, 2, 2, 2, 3}));
}

TEST(LibrarySortTest, CustomComparatorDescending) {
    std::vector<int> data = {1, 3, 2, 5, 4};
    lab4::library_sort(data, std::greater<int>());
    EXPECT_EQ(data, (std::vector<int>{5, 4, 3, 2, 1}));
}

// ------------------------------ spreadsort ---------------------------------

TEST(SpreadsortTest, SortsIntVector) {
    std::vector<int> data = sampleInts();
    lab4::spreadsort(data);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
    std::vector<int> expected = data;
    std::sort(expected.begin(), expected.end());
    EXPECT_EQ(data, expected);
}

TEST(SpreadsortTest, SortsRawArray) {
    int array[] = {1000, -1000, 0, 55, -1};
    lab4::spreadsort(std::begin(array), std::end(array));
    EXPECT_TRUE(std::is_sorted(std::begin(array), std::end(array)));
}

TEST(SpreadsortTest, HandlesEmptyAndSingleton) {
    std::vector<int> empty;
    lab4::spreadsort(empty);
    EXPECT_TRUE(empty.empty());

    std::vector<int> single = {7};
    lab4::spreadsort(single);
    EXPECT_EQ(single, std::vector<int>{7});
}

TEST(SpreadsortTest, HandlesLargeRange) {
    std::vector<long long> data = {9000000000LL, -9000000000LL, 1LL, 0LL,
                                   123456789LL};
    lab4::spreadsort(data);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
}

TEST(SpreadsortTest, SortsUserDefinedObjectsWithExtractor) {
    std::vector<Book> books = sampleBooks();
    lab4::spreadsort(books, ByPages());
    EXPECT_TRUE(isSortedByPages(books));
}

TEST(SpreadsortTest, SortsManyElements) {
    std::vector<int> data;
    for (int i = 99; i >= -100; --i) {
        data.push_back(i * 37 % 101);
    }
    lab4::spreadsort(data);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
}

// -------------------- branch coverage: rebalancing paths --------------------

TEST(LibrarySortTest, SortsAscendingAndDescendingInputs) {
    std::vector<int> ascending;
    std::vector<int> descending;
    for (int i = 0; i < 120; ++i) {
        ascending.push_back(i);
        descending.push_back(119 - i);
    }
    lab4::library_sort(ascending);
    lab4::library_sort(descending);
    EXPECT_TRUE(std::is_sorted(ascending.begin(), ascending.end()));
    EXPECT_TRUE(std::is_sorted(descending.begin(), descending.end()));
    EXPECT_EQ(ascending.front(), 0);
    EXPECT_EQ(descending.back(), 119);
}

TEST(LibrarySortTest, RebalancesOnManyRandomInsertions) {
    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-1000, 1000);
    std::vector<int> data;
    for (int i = 0; i < 300; ++i) {
        data.push_back(dist(rng));
    }
    std::vector<int> expected = data;
    std::sort(expected.begin(), expected.end());
    lab4::library_sort(data);
    EXPECT_EQ(data, expected);
}

TEST(LibrarySortTest, KeepsInsertionOrderForEqualKeys) {
    struct Item {
        int key;
        int order;
    };
    std::vector<Item> data = {{1, 0}, {1, 1}, {1, 2}, {0, 3}, {2, 4}, {1, 5}, {0, 6}};
    lab4::library_sort(data, [](const Item& a, const Item& b) {
        return a.key < b.key;
    });
    for (std::size_t i = 1; i < data.size(); ++i) {
        ASSERT_LE(data[i - 1].key, data[i].key);
        if (data[i - 1].key == data[i].key) {
            EXPECT_LT(data[i - 1].order, data[i].order);
        }
    }
}

TEST(SpreadsortTest, AllEqualKeysLargeArray) {
    std::vector<int> data(100, 7);
    lab4::spreadsort(data);
    EXPECT_EQ(data, std::vector<int>(100, 7));
}

TEST(SpreadsortTest, RecursesOnWideKeyRange) {
    std::mt19937 rng(7);
    std::uniform_int_distribution<long long> dist(-1000000000LL, 1000000000LL);
    std::vector<long long> data;
    for (int i = 0; i < 300; ++i) {
        data.push_back(dist(rng));
    }
    std::vector<long long> expected = data;
    std::sort(expected.begin(), expected.end());
    lab4::spreadsort(data);
    EXPECT_EQ(data, expected);
}

TEST(SpreadsortTest, SortsUnsignedKeys) {
    std::vector<unsigned> data = {5u, 0u, 4294967295u, 3u, 100u};
    lab4::spreadsort(data);
    EXPECT_TRUE(std::is_sorted(data.begin(), data.end()));
    EXPECT_EQ(data.front(), 0u);
    EXPECT_EQ(data.back(), 4294967295u);
}

TEST(SpreadsortTest, ExtractorWithEqualKeys) {
    std::vector<Book> books = {{"a", 5}, {"b", 5}, {"c", 1}, {"d", 5}, {"e", 1}};
    lab4::spreadsort(books, ByPages());
    EXPECT_TRUE(isSortedByPages(books));
}
