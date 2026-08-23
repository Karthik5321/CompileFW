#pragma once
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include "core/Type/UniqueList.h"
#include "framework/test.hpp"

TEST(62, "test_uniquelist_default_constructor_is_empty", "a default-constructed UniqueList is empty") {
    UniqueList<int> list;
    EQUAL(list.size(), 0);
    ASSERT(list.empty());
}

TEST(63, "test_uniquelist_initializer_list_dedupes", "constructing from {1,2,2,3,1} dedupes to size 3") {
    UniqueList<int> list{1, 2, 2, 3, 1};
    EQUAL(list.size(), 3);
    ASSERT_NOT(list.isNonExist(1));
    ASSERT_NOT(list.isNonExist(2));
    ASSERT_NOT(list.isNonExist(3));
}

TEST(64, "test_uniquelist_vector_constructor_dedupes", "constructing from a vector with duplicates dedupes") {
    std::vector<int> source{4, 5, 5, 6};
    UniqueList<int> list(source);
    EQUAL(list.size(), 3);
    ASSERT_NOT(list.isNonExist(4));
    ASSERT_NOT(list.isNonExist(5));
    ASSERT_NOT(list.isNonExist(6));
}

TEST(65, "test_uniquelist_isNonExist_false_for_present_value", "isNonExist returns false for a value present in the list") {
    UniqueList<int> list{1, 2, 3};
    EQUAL(list.isNonExist(2), false);
}

TEST(66, "test_uniquelist_isNonExist_true_for_absent_value", "isNonExist returns true for a value absent from the list") {
    UniqueList<int> list{1, 2, 3};
    EQUAL(list.isNonExist(42), true);
}

TEST(67, "test_uniquelist_insert_adds_new_value", "insert adds a new value and reports success") {
    UniqueList<int> list;
    bool inserted = list.insert(10);
    EQUAL(inserted, true);
    EQUAL(list.size(), 1);
    ASSERT_NOT(list.isNonExist(10));
}

TEST(68, "test_uniquelist_insert_duplicate_is_noop", "inserting a duplicate value is a no-op and reports failure") {
    UniqueList<int> list;
    list.insert(10);
    bool insertedAgain = list.insert(10);
    EQUAL(insertedAgain, false);
    EQUAL(list.size(), 1);
}

TEST(69, "test_uniquelist_get_returns_value_at_index", "get returns the value at a given index") {
    UniqueList<int> list{10, 20, 30};
    EQUAL(list.get(0), 10);
    EQUAL(list.get(2), 30);
}

TEST(70, "test_uniquelist_get_out_of_bounds_throws", "get throws std::out_of_range for an out-of-bounds index") {
    UniqueList<int> list{1, 2};
    ASSERT_THROW(list.get(5), std::out_of_range);
}

TEST(71, "test_uniquelist_operator_index_matches_get", "operator[] returns the same value as get") {
    UniqueList<int> list{7, 8, 9};
    EQUAL(list[1], 8);
}

TEST(72, "test_uniquelist_operator_index_out_of_bounds_throws", "operator[] throws std::out_of_range for an out-of-bounds index") {
    UniqueList<int> list{1};
    ASSERT_THROW(list[1], std::out_of_range);
}

TEST(73, "test_uniquelist_extend_vector_dedupes_against_existing", "extend with a vector dedupes against existing values") {
    UniqueList<int> list{1, 2};
    list.extend(std::vector<int>{2, 3, 4});
    EQUAL(list.size(), 4);
    ASSERT_NOT(list.isNonExist(3));
    ASSERT_NOT(list.isNonExist(4));
}

TEST(74, "test_uniquelist_extend_uniquelist_dedupes_against_existing", "extend with another UniqueList dedupes against existing values") {
    UniqueList<int> list{1, 2};
    UniqueList<int> other{2, 3};
    list.extend(other);
    EQUAL(list.size(), 3);
    EQUAL(other.size(), 2);
}

TEST(75, "test_uniquelist_extend_initializer_list_dedupes", "extend with an initializer list dedupes against existing values") {
    UniqueList<int> list{1};
    list.extend({1, 2, 3});
    EQUAL(list.size(), 3);
}

TEST(76, "test_uniquelist_erase_removes_existing_value", "erase removes an existing value and reports one removal") {
    UniqueList<int> list{1, 2, 3};
    std::size_t removed = list.erase(2);
    EQUAL(removed, 1);
    EQUAL(list.size(), 2);
    ASSERT(list.isNonExist(2));
}

TEST(77, "test_uniquelist_erase_missing_value_is_noop", "erase of a missing value is a no-op and reports zero removals") {
    UniqueList<int> list{1, 2, 3};
    std::size_t removed = list.erase(42);
    EQUAL(removed, 0);
    EQUAL(list.size(), 3);
}

TEST(78, "test_uniquelist_find_returns_iterator_to_value", "find returns an iterator pointing at the matching value") {
    UniqueList<int> list{1, 2, 3};
    auto it = list.find(2);
    ASSERT_NOT(it == list.end());
    EQUAL(*it, 2);
}

TEST(79, "test_uniquelist_find_missing_returns_end", "find returns end() when the value is absent") {
    UniqueList<int> list{1, 2, 3};
    auto it = list.find(42);
    ASSERT(it == list.end());
}

TEST(80, "test_uniquelist_remove_by_index_shifts_elements", "remove by index shifts subsequent elements down") {
    UniqueList<int> list{1, 2, 3};
    list.remove(1);
    EQUAL(list.size(), 2);
    EQUAL(list.get(0), 1);
    EQUAL(list.get(1), 3);
}

TEST(81, "test_uniquelist_remove_out_of_bounds_throws", "remove throws std::out_of_range for an out-of-bounds index") {
    UniqueList<int> list{1, 2};
    ASSERT_THROW(list.remove(9), std::out_of_range);
}

TEST(82, "test_uniquelist_clear_empties_list", "clear empties the list") {
    UniqueList<int> list{1, 2, 3};
    list.clear();
    EQUAL(list.size(), 0);
    ASSERT(list.empty());
}

TEST(83, "test_uniquelist_iteration_visits_all_values_in_insertion_order", "range-based iteration visits all values in insertion order") {
    UniqueList<int> list{1, 2, 3};
    std::vector<int> seen;
    for (const auto& value : list) {
        seen.push_back(value);
    }
    EQUAL(seen.size(), 3);
    EQUAL(seen[0], 1);
    EQUAL(seen[1], 2);
    EQUAL(seen[2], 3);
}

TEST(84, "test_uniquelist_equality_ignores_order", "equality between two lists with the same content ignores insertion order") {
    UniqueList<int> a{1, 2, 3};
    UniqueList<int> b{3, 2, 1};
    ASSERT(a == b);
    ASSERT_NOT(a != b);
}

TEST(85, "test_uniquelist_equality_false_for_different_content", "equality is false when list content differs") {
    UniqueList<int> a{1, 2, 3};
    UniqueList<int> b{1, 2, 4};
    ASSERT_NOT(a == b);
    ASSERT(a != b);
}

TEST(86, "test_uniquelist_equality_false_for_different_size", "equality is false when list sizes differ") {
    UniqueList<int> a{1, 2, 3};
    UniqueList<int> b{1, 2};
    ASSERT(a != b);
}

TEST(87, "test_uniquelist_ordering_is_content_based_not_insertion_order", "operator< is false both ways for lists with the same content in different order") {
    UniqueList<int> a{1, 2, 3};
    UniqueList<int> b{3, 2, 1};
    ASSERT_NOT(a < b);
    ASSERT_NOT(b < a);
}

TEST(88, "test_uniquelist_works_with_string_type", "UniqueList dedupes correctly when instantiated with std::string") {
    UniqueList<std::string> list{"a", "b", "a"};
    EQUAL(list.size(), 2);
    ASSERT_NOT(list.isNonExist("a"));
    ASSERT_NOT(list.isNonExist("b"));
}
