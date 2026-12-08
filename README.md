# C++17 Data Structures & Algorithm Benchmark Lab

A C++17 implementation and empirical benchmarking lab covering core data structures and sorting algorithms, paired with a Chart.js and interactive stepper web visualizer (`docs/visualizer.js`) and automated GitHub Actions workflows (`.github/workflows/cpp_benchmark.yml`).

---

## Problem -> Approach -> Engineering Trade-offs

### The Problem
Asymptotic complexity (`O(n log n)` vs. `O(n^2)` or hash probing behavior) only tells part of the story in practice. Cache locality, compiler optimizations, dynamic resizes, and CI runner CPU jitter all affect real-world latency, while step-by-step operations can be hard to trace from raw code alone.

### The Approach
This repository combines strict C++17 implementations, `<cassert>` unit tests, `<chrono>` benchmarks, and a browser visualizer:
1. **Core C++17 Data Structures & Sorting (`cpp/dsa_lab.hpp`):** Implements `SinglyLinkedList`, `LinearProbeHashTable`, `BinarySearchTree`, `bubble_sort`, and `merge_sort` under strict compiler warning flags (`-std=c++17 -O2 -Wall -Wextra -Wpedantic`).
2. **Automated Verification & Benchmarking (`cpp/tests.cpp` & `cpp/benchmark.cpp`):** Validates correctness with `<cassert>` unit tests and measures runtime across input sizes `N` using `std::chrono` with warmups/iterations and structured CSV/JSON output for CI (`cpp_benchmark.yml`) and `docs/data/`.
3. **Interactive Visualizer & Stepper (`docs/index.html`, `docs/style.css`, `docs/visualizer.js`):** Renders benchmark series in Chart.js alongside a step-by-step operation tracer for sorting and data structure mutations.

### Engineering Trade-offs
* **`-O2` Optimization with Strict Warnings (`-Wall -Wextra -Wpedantic`) vs. Unoptimized Debug Builds Only:** Testing under `-O2` exposes uninitialized reads, strict-aliasing or pointer/iterator assumptions, and real release-mode timing behavior that unoptimized builds can hide.
* **Tombstone Markers in `LinearProbeHashTable` vs. Backward-Shift Deletion:** Using tombstones keeps `erase` simple and fast while preserving probe chains, at the cost of tracking load factor carefully and triggering resize/rehash thresholds so stale tombstones do not degrade lookups.
* **Warmups, Multiple Iterations, and Bounded Large `N` in CI vs. Single-Pass Unbounded Runs:** Running warmups and multiple samples per `N` reduces CI timing noise, while keeping large `N` caps reasonable for `O(n^2)` `bubble_sort` prevents workflow timeouts on shared runners.

---

## Repository Layout

* `.github/workflows/cpp_benchmark.yml` - CI workflow building C++17 tests and benchmarks
* `cpp/dsa_lab.hpp` - C++17 data structures and sorting implementations
* `cpp/tests.cpp` - `<cassert>` unit test suite
* `cpp/benchmark.cpp` - `<chrono>` timing harness across input sizes `N`
* `docs/index.html` - Visualizer page and expandable Runbook & Repro Notes drawer
* `docs/style.css` - Dark-slate layout and high-contrast runbook styling
* `docs/visualizer.js` - Chart.js timing chart and interactive algorithm/structure stepper
* `docs/data/` - Generated benchmark timing data loaded by the visualizer

---

## System Architecture

```mermaid
flowchart LR
    HPP[cpp/dsa_lab.hpp] --> TESTS[cpp/tests.cpp <cassert>]
    HPP --> BENCH[cpp/benchmark.cpp <chrono>]
    BENCH -->|CSV / JSON in docs/data/| CI[.github/workflows/cpp_benchmark.yml]
    BENCH -->|Benchmark Series| VIZ[docs/visualizer.js + Chart.js]
```
