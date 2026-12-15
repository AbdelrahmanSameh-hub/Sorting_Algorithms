# Sorting in Practice

A self-contained, reproducible C++17 experimental algorithmics benchmark suite comparing classical and modern sorting algorithms across 32-bit and 64-bit unsigned integer keys and six input distributions.

## Algorithms Benchmarked

- **`std_sort`**: Standard library `std::sort` (Introsort).
- **`pdqsort`**: Pattern-Defeating Quicksort (`include/pdqsort.hpp`) with branchless block partitioning, pattern detection, equal-element grouping, and heapsort fallback.
- **`quicksort_baseline`**: Textbook in-place Quicksort with median-of-three pivot selection, Hoare partitioning, and configurable insertion sort cutoff (default `threshold = 16`).
- **`quicksort_no_cutoff`**: Ablation variant of `quicksort_baseline` with insertion sort cutoff disabled (`threshold = 1`).
- **`radix_sort_lsd`**: 8-bit (base-256) LSD Radix Sort for `uint32_t` (4 passes) and `uint64_t` (8 passes) with single auxiliary buffer reuse.

## Input Distributions

Generated deterministically via `std::mt19937_64` with separate `Eval` and `Tuning` seed splits (`include/data_generator.hpp`):

- `uniform`: Uniformly distributed random integers across the full key range.
- `nearly_sorted_1pct`: Sorted array with 1% random swaps.
- `nearly_sorted_5pct`: Sorted array with 5% random swaps.
- `high_duplicates`: Discrete uniform distribution over 10 unique keys.
- `zipfian`: Skewed Zipfian distribution ($\alpha = 1.2$).
- `reverse_sorted`: Strictly descending order.

## Directory Structure

```text
.
├── CMakeLists.txt
├── README.md
├── include/
│   ├── algorithms.hpp
│   ├── data_generator.hpp
│   └── pdqsort.hpp
├── scripts/
│   └── analyze.py
└── src/
    ├── benchmark.cpp
    └── test_correctness.cpp
```

## Quick Start (One-Command Pipeline)

### Using CMake (Linux / macOS / Windows)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release && ./build/test_correctness && ./build/benchmark && python scripts/analyze.py
```

On Windows PowerShell (single-config MinGW/Ninja or multi-config MSVC):

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release; if ($LASTEXITCODE -eq 0) { cmake --build build --config Release }; if ($LASTEXITCODE -eq 0) { .\build\test_correctness.exe }; if ($LASTEXITCODE -eq 0) { .\build\benchmark.exe }; if ($LASTEXITCODE -eq 0) { python scripts/analyze.py }
```

### Direct `g++` Build (No CMake Required)

```bash
mkdir -p build && g++ -std=c++17 -O3 -march=native -Wall -Wextra -Wpedantic -Iinclude src/test_correctness.cpp -o build/test_correctness && g++ -std=c++17 -O3 -march=native -Wall -Wextra -Wpedantic -Iinclude src/benchmark.cpp -o build/benchmark && ./build/test_correctness && ./build/benchmark && python scripts/analyze.py
```

On Windows PowerShell with `g++`:

```powershell
New-Item -ItemType Directory -Force build | Out-Null; g++ -std=c++17 -O3 -march=native -Wall -Wextra -Wpedantic -Iinclude src/test_correctness.cpp -o build\test_correctness.exe; if ($LASTEXITCODE -eq 0) { g++ -std=c++17 -O3 -march=native -Wall -Wextra -Wpedantic -Iinclude src/benchmark.cpp -o build\benchmark.exe }; if ($LASTEXITCODE -eq 0) { .\build\test_correctness.exe }; if ($LASTEXITCODE -eq 0) { .\build\benchmark.exe }; if ($LASTEXITCODE -eq 0) { python scripts/analyze.py }
```

## Individual Steps

1. **Build**:
   ```bash
   cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
   cmake --build build --config Release
   ```

2. **Run Correctness Suite**:
   ```bash
   ./build/test_correctness
   ```

3. **Run Evaluation Benchmark** (`N in {10^4, 10^5, 10^6, 10^7}`, 2 warm-up + 10 timed iterations):
   ```bash
   ./build/benchmark
   ```
   Outputs `results/benchmark_results.csv`.

4. **Run Insertion Sort Cutoff Tuning** (`threshold in {4, 8, 16, 32, 64}` on the `Tuning` seed split):
   ```bash
   ./build/benchmark --tune
   ```
   Outputs `results/tuning_results.csv`.

5. **Analyze Results and Generate Plots** (requires `pandas`, `scipy`, `matplotlib`):
   ```bash
   python scripts/analyze.py
   ```
   Outputs:
   - `plots/scaling_32bit.png`
   - `plots/scaling_64bit.png`
   - `plots/distributions_10M.png`
   - `results/summary_table.md`
