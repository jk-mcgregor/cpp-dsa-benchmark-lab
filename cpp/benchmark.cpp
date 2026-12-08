/**
 * C++17 Microsecond Benchmark Runner using <chrono>.
 *
 * Benchmarks operations across N = {100, 1000, 5000, 10000}:
 *  1. SinglyLinkedList vs std::vector sequential push_back + lookup
 *  2. LinearProbeHashTable insert + lookup (also records final load factor)
 *  3. BinarySearchTree insert + search + height
 *  4. Bubble Sort O(n^2) vs Merge Sort O(n log n)
 *
 * Writes results to docs/data/benchmarks.json using only the C++17 standard library.
 */

#include "dsa_lab.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using Clock = std::chrono::high_resolution_clock;

struct BenchmarkRow {
    int n = 0;
    double linked_list_insert_us = 0.0;
    double vector_insert_us = 0.0;
    double linked_list_search_us = 0.0;
    double vector_search_us = 0.0;
    double hash_insert_us = 0.0;
    double hash_search_us = 0.0;
    double hash_load_factor = 0.0;
    double bst_insert_us = 0.0;
    double bst_search_us = 0.0;
    int bst_height = 0;
    double bubble_sort_us = 0.0;
    double merge_sort_us = 0.0;
};

template <typename Func>
static double measure_microseconds(Func&& fn) {
    auto start = Clock::now();
    fn();
    auto end = Clock::now();
    std::chrono::duration<double, std::micro> elapsed = end - start;
    return elapsed.count();
}

static std::vector<int> generate_random_data(int n, unsigned int seed) {
    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> dist(1, n * 10);
    std::vector<int> data(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        data[static_cast<std::size_t>(i)] = dist(rng);
    }
    return data;
}

static BenchmarkRow run_benchmark_for_n(int n, unsigned int seed) {
    BenchmarkRow row;
    row.n = n;

    std::vector<int> base_data = generate_random_data(n, seed);

    // Pre-generate lookup keys (mix of present and absent keys)
    std::vector<int> queries;
    queries.reserve(200);
    for (int i = 0; i < 100; ++i) {
        queries.push_back(base_data[static_cast<std::size_t>(i % n)]);
        queries.push_back(n * 10 + i + 1);
    }

    // 1. Singly Linked List vs std::vector
    dsa_lab::SinglyLinkedList<int> sll;
    std::vector<int> vec;

    row.linked_list_insert_us = measure_microseconds([&]() {
        for (int v : base_data) {
            sll.push_back(v);
        }
    });

    row.vector_insert_us = measure_microseconds([&]() {
        for (int v : base_data) {
            vec.push_back(v);
        }
    });

    volatile bool found_sink = false;
    row.linked_list_search_us = measure_microseconds([&]() {
        for (int q : queries) {
            found_sink = sll.contains(q);
        }
    });

    row.vector_search_us = measure_microseconds([&]() {
        for (int q : queries) {
            found_sink = dsa_lab::vector_contains(vec, q);
        }
    });
    (void)found_sink;

    // 2. Linear-Probe Hash Table
    dsa_lab::LinearProbeHashTable ht(32);
    std::vector<std::string> keys;
    keys.reserve(static_cast<std::size_t>(n));
    for (int i = 0; i < n; ++i) {
        keys.push_back("item_" + std::to_string(i));
    }

    row.hash_insert_us = measure_microseconds([&]() {
        for (int i = 0; i < n; ++i) {
            ht.insert(keys[static_cast<std::size_t>(i)], base_data[static_cast<std::size_t>(i)]);
        }
    });

    volatile int val_sink = 0;
    row.hash_search_us = measure_microseconds([&]() {
        for (int i = 0; i < 200; ++i) {
            int out_val = 0;
            if (ht.get(keys[static_cast<std::size_t>(i % n)], out_val)) {
                val_sink = out_val;
            }
        }
    });
    (void)val_sink;
    row.hash_load_factor = ht.load_factor();

    // 3. Binary Search Tree
    dsa_lab::BinarySearchTree bst;
    row.bst_insert_us = measure_microseconds([&]() {
        for (int v : base_data) {
            bst.insert(v);
        }
    });

    row.bst_search_us = measure_microseconds([&]() {
        for (int q : queries) {
            found_sink = bst.search(q);
        }
    });
    row.bst_height = bst.height();

    // 4. Bubble Sort vs Merge Sort
    std::vector<int> bubble_vec = base_data;
    std::vector<int> merge_vec = base_data;

    row.bubble_sort_us = measure_microseconds([&]() {
        dsa_lab::bubble_sort(bubble_vec);
    });

    row.merge_sort_us = measure_microseconds([&]() {
        dsa_lab::merge_sort(merge_vec);
    });

    return row;
}

static fs::path resolve_output_json_path() {
    fs::path cwd = fs::current_path();
    if (fs::exists(cwd / "cpp" / "benchmark.cpp")) {
        return cwd / "docs" / "data" / "benchmarks.json";
    }
    if (fs::exists(cwd.parent_path() / "cpp" / "benchmark.cpp")) {
        return cwd.parent_path() / "docs" / "data" / "benchmarks.json";
    }
    return cwd / "docs" / "data" / "benchmarks.json";
}

int main() {
    const std::vector<int> sizes = {100, 1000, 5000, 10000};
    std::vector<BenchmarkRow> results;
    results.reserve(sizes.size());

    unsigned int seed = 42017U;
    for (int n : sizes) {
        results.push_back(run_benchmark_for_n(n, seed + static_cast<unsigned int>(n)));
    }

    fs::path out_path = resolve_output_json_path();
    fs::create_directories(out_path.parent_path());

    std::ofstream out(out_path, std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        std::cerr << "Failed to open output JSON file: " << out_path << std::endl;
        return 1;
    }

    out << std::fixed << std::setprecision(2);
    out << "{\n";
    out << "  \"language\": \"C++17\",\n";
    out << "  \"unit\": \"microseconds\",\n";
    out << "  \"input_sizes\": [100, 1000, 5000, 10000],\n";
    out << "  \"results\": [\n";

    for (std::size_t i = 0; i < results.size(); ++i) {
        const BenchmarkRow& r = results[i];
        out << "    {\n";
        out << "      \"n\": " << r.n << ",\n";
        out << "      \"linked_list_insert_us\": " << r.linked_list_insert_us << ",\n";
        out << "      \"vector_insert_us\": " << r.vector_insert_us << ",\n";
        out << "      \"linked_list_search_us\": " << r.linked_list_search_us << ",\n";
        out << "      \"vector_search_us\": " << r.vector_search_us << ",\n";
        out << "      \"hash_insert_us\": " << r.hash_insert_us << ",\n";
        out << "      \"hash_search_us\": " << r.hash_search_us << ",\n";
        out << "      \"hash_load_factor\": " << std::setprecision(4) << r.hash_load_factor << std::setprecision(2) << ",\n";
        out << "      \"bst_insert_us\": " << r.bst_insert_us << ",\n";
        out << "      \"bst_search_us\": " << r.bst_search_us << ",\n";
        out << "      \"bst_height\": " << r.bst_height << ",\n";
        out << "      \"bubble_sort_us\": " << r.bubble_sort_us << ",\n";
        out << "      \"merge_sort_us\": " << r.merge_sort_us << "\n";
        out << "    }" << (i + 1 < results.size() ? "," : "") << "\n";
    }

    out << "  ]\n";
    out << "}\n";
    out.close();

    std::cout << "Benchmarks written to: " << out_path << std::endl;
    return 0;
}
