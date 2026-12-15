# Experimental Analysis of Sorting Algorithms in C++17

## 1. Introduction

Sorting is a fundamental operation in computer science, governing data retrieval efficiency and downstream algorithmic performance.

While general-purpose standard libraries rely on hybrid comparison-based algorithms, specialized non-comparison methods, such as Radix Sort, offer theoretical linear-time complexity.

This report evaluates and compares the empirical performance of standard library sorting (`std::sort`), Pattern-Defeating Quicksort (`pdqsort`), baseline Quicksort, and LSD Radix Sort across varying input sizes, distributions, and key bit-widths.

---

## 2. Methodology

The benchmarking suite was implemented in C++17 and evaluated across five distinct input distributions: Uniform Random, Nearly Sorted (1% Swaps), Nearly Sorted (5% Swaps), Reverse Sorted, and High Duplicates (10 Keys).

Input sizes ($N$) were scaled logarithmically from $10^2$ to $10^6$ elements to observe asymptotic runtime trends.

Experiments were conducted separately for both 32-bit and 64-bit integer keys to isolate the impact of key width on memory bandwidth and multi-pass overhead.

Median execution time (in milliseconds) was recorded across multiple iterations for each configuration to eliminate operating system jitter and cache warm-up anomalies.

---

## 3. Experimental Results and Analysis

### 3.1 Scaling Behavior and Asymptotic Complexity

All algorithms exhibit parallel linear scaling slopes on the log-log plot, confirming their theoretical computational complexity, with LSD Radix Sort maintaining a consistent execution time advantage due to its $O(N)$ linearity.

Increasing key width to 64 bits doubles the required passes for LSD Radix Sort, increasing memory bandwidth pressure and narrowing its performance advantage over comparison-based algorithms.

### 3.2 Sensitivity to Input Distributions

Comparison-based adaptive algorithms, particularly `pdqsort` and `std::sort`, demonstrate significant speedups on structured inputs such as Nearly Sorted and Reverse Sorted arrays by detecting existing runs and minimizing swaps.

In contrast, LSD Radix Sort exhibits data-oblivious behavior, maintaining nearly identical execution times regardless of input order or duplicate density.

On datasets with high duplicate counts (10 unique keys), `pdqsort` leverages pattern-defeating partitioning to match or outperform non-comparison approaches, whereas baseline Quicksort degrades without three-way partitioning.

---

## 4. Conclusion

The empirical results confirm that algorithm selection depends heavily on key width and expected input structure.

For 32-bit keys on large, unstructured datasets, LSD Radix Sort provides superior throughput due to its linear scaling.

However, as key width increases to 64 bits or when input data exhibits partial ordering or high redundancy, adaptive hybrid algorithms like `pdqsort` and `std::sort` offer more balanced, cache-friendly performance without extra auxiliary memory overhead.