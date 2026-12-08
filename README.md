# C++17 Data Structures & Algorithm Benchmark Lab

A zero-dependency **C++17 Data Structures & Algorithm Benchmark Lab** paired with an interactive **GitHub Pages Web Visualizer**.

The C++17 library implements four core structures and algorithms from scratch using only the C++ standard library, measures microsecond execution times across input sizes (`N = 100, 1,000, 5,000, 10,000`), and exports JSON results for an interactive browser lab.

---

## Problem -> Approach -> Engineering Trade-offs

### The Problem
Big-O notation describes how an algorithm scales as input size grows, but students and developers often struggle to connect abstract time complexity (`O(n^2)` vs. `O(n log n)`, or contiguous memory vs. pointer-linked nodes) to real microsecond wall-clock times. At the same time, running native C++ compilation on a public web server introduces operational overhead and security risks.

### The Approach
1. **Native C++17 Standard Library Implementation (`cpp/dsa_lab.hpp`):** Implements a Singly Linked List (compared against `std::vector`), an Open-Addressing Hash Table with linear probing and load-factor tracking, a Binary Search Tree (insert, search, in-order traversal, height), and Bubble Sort vs. Merge Sort.
2. **Automated Benchmarking & CI (`cpp/benchmark.cpp`, `cpp/tests.cpp`, `.github/workflows/cpp_benchmark.yml`):** Compiles with `g++ -std=c++17 -Wall -Wextra`, runs unit tests with `<cassert>`, benchmarks `N = 100, 1,000, 5,000, 10,000` using `std::chrono::high_resolution_clock`, and writes `docs/data/benchmarks.json`.
3. **Client-Side Interactive Lab (`docs/`):** Hosts a Chart.js Big-O Runtime Lab (linear and logarithmic scales) alongside an animated step-by-step algorithm visualizer (Bubble Sort, Merge Sort, and Binary Search) on GitHub Pages.

### Engineering Trade-offs
* **Pre-Computed Native C++ Benchmarks in CI + Static JSON on GitHub Pages vs. Live Cloud C++ Execution Server:** Running a cloud server to compile and execute C++ code for every visitor adds compute overhead and requires sandboxing. Running `g++` inside GitHub Actions on push/schedule and committing `docs/data/benchmarks.json` provides **authentic native C++ microsecond timings** and **instant browser loading** via GitHub Pages. The trade-off is that visitors explore pre-measured C++ timings for `N` up to `10,000` rather than submitting arbitrary C++ source code from the browser.
* **Open-Addressing Linear Probing vs. Chaining Hash Table:** Linear probing keeps entries in a single contiguous array, improving CPU cache locality, though high load factors can cause clustering. Tracking `load_factor()` makes that trade-off visible.
* **Custom Step Recording in Browser Stepper vs. Pre-Recorded Video:** Generating step snapshots in `docs/visualizer.js` lets visitors pause, step forward one comparison/swap at a time, and switch array distributions (`Random`, `Nearly Sorted`, `Reversed`) interactively on static assets.

---

## System Architecture

```mermaid
flowchart LR
    SRC[cpp/dsa_lab.hpp\ncpp/benchmark.cpp\ncpp/tests.cpp] -->|g++ -std=c++17 -Wall -Wextra| CI[GitHub Actions Runner]
    CI -->|Run Unit Tests| ASSERT[tests_runner\n<cassert>]
    CI -->|Measure Microseconds| BENCH[benchmark_runner\nstd::chrono]
    BENCH -->|Write Metrics| JSON[docs/data/benchmarks.json]
    JSON -->|Commit & Push| REPO[GitHub Public Repository]
    REPO -->|Serve /docs| PAGES[GitHub Pages\nBig-O Lab + Stepper]
```
