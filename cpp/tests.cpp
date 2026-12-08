/**
 * Unit tests for cpp/dsa_lab.hpp using standard <cassert>.
 * Compile with: g++ -std=c++17 -Wall -Wextra -O2 cpp/tests.cpp -o tests_runner
 */

#include "dsa_lab.hpp"

#include <cassert>
#include <iostream>
#include <string>
#include <vector>

static void test_singly_linked_list_and_vector() {
    dsa_lab::SinglyLinkedList<int> list;
    std::vector<int> vec;

    assert(list.empty());
    assert(list.size() == 0);

    for (int i = 0; i < 50; ++i) {
        list.push_back(i * 10);
        vec.push_back(i * 10);
    }

    assert(!list.empty());
    assert(list.size() == 50);
    assert(list.contains(0));
    assert(list.contains(240));
    assert(list.contains(490));
    assert(!list.contains(999));

    assert(dsa_lab::vector_contains(vec, 240));
    assert(!dsa_lab::vector_contains(vec, 999));

    list.push_front(-5);
    assert(list.size() == 51);
    assert(list.contains(-5));
}

static void test_linear_probe_hash_table() {
    dsa_lab::LinearProbeHashTable ht(8);
    assert(ht.size() == 0);
    assert(ht.load_factor() == 0.0);

    for (int i = 0; i < 40; ++i) {
        ht.insert("ride_" + std::to_string(i), i * 5);
    }

    assert(ht.size() == 40);
    assert(ht.load_factor() > 0.0 && ht.load_factor() <= 0.70);

    int val = -1;
    assert(ht.get("ride_12", val));
    assert(val == 60);

    // Overwrite existing key
    ht.insert("ride_12", 75);
    assert(ht.get("ride_12", val));
    assert(val == 75);
    assert(ht.size() == 40);

    // Erase key and verify lookup still works
    assert(ht.erase("ride_12"));
    assert(!ht.get("ride_12", val));
    assert(ht.size() == 39);
    assert(ht.get("ride_39", val));
    assert(val == 195);
}

static void test_binary_search_tree() {
    dsa_lab::BinarySearchTree bst;
    assert(bst.height() == 0);
    assert(bst.size() == 0);

    std::vector<int> keys = {50, 30, 70, 20, 40, 60, 80};
    for (int k : keys) {
        assert(bst.insert(k));
    }
    // Duplicate insert returns false
    assert(!bst.insert(50));

    assert(bst.size() == 7);
    assert(bst.height() == 3);
    assert(bst.search(60));
    assert(!bst.search(99));

    std::vector<int> sorted = bst.in_order_traversal();
    std::vector<int> expected = {20, 30, 40, 50, 60, 70, 80};
    assert(sorted == expected);
}

static void test_sorting_algorithms() {
    std::vector<int> unsorted = {42, -7, 19, 0, 105, -7, 13, 88, 3, -100};

    std::vector<int> bubble_copy = unsorted;
    std::vector<int> merge_copy = unsorted;

    dsa_lab::bubble_sort(bubble_copy);
    dsa_lab::merge_sort(merge_copy);

    std::vector<int> expected = {-100, -7, -7, 0, 3, 13, 19, 42, 88, 105};
    assert(bubble_copy == expected);
    assert(merge_copy == expected);

    // Empty and single-element arrays
    std::vector<int> empty_arr;
    dsa_lab::bubble_sort(empty_arr);
    dsa_lab::merge_sort(empty_arr);
    assert(empty_arr.empty());

    std::vector<int> single_arr = {77};
    dsa_lab::bubble_sort(single_arr);
    dsa_lab::merge_sort(single_arr);
    assert(single_arr == std::vector<int>{77});
}

int main() {
    test_singly_linked_list_and_vector();
    test_linear_probe_hash_table();
    test_binary_search_tree();
    test_sorting_algorithms();

    std::cout << "ALL C++17 DSA UNIT TESTS PASSED!" << std::endl;
    return 0;
}
