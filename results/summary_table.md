# Sorting in Practice — Benchmark Summary

## Wilcoxon Signed-Rank Tests (vs. `std::sort`)

Paired across `(key_type, distribution, N)` median runtimes (two-sided test; speedup > 1.0 indicates faster than `std::sort`).

| Scope | Comparison | Pairs | W-statistic | p-value | Median Speedup | Wins / Losses |
|---|---|---:|---:|---:|---:|---:|
| All (32-bit + 64-bit) | pdqsort vs std::sort | 48 | 72.0 | 2.61e-09 | 1.68x | 44 / 4 |
| All (32-bit + 64-bit) | LSD Radix Sort (8-bit) vs std::sort | 48 | 543.0 | 0.6509 | 0.90x | 20 / 28 |
| uint32_t | pdqsort vs std::sort | 24 | 10.0 | 5.13e-06 | 1.66x | 23 / 1 |
| uint32_t | LSD Radix Sort (8-bit) vs std::sort | 24 | 108.0 | 0.2405 | 1.30x | 13 / 11 |
| uint64_t | pdqsort vs std::sort | 24 | 27.0 | 0.0001 | 1.68x | 21 / 3 |
| uint64_t | LSD Radix Sort (8-bit) vs std::sort | 24 | 88.0 | 0.0787 | 0.67x | 7 / 17 |

## Performance at N = 10,000,000

| Key Type | Distribution | Algorithm | Median (ms) | IQR (ms) | ns/elem | Peak Aux Memory (MB) |
|---|---|---|---:|---:|---:|---:|
| `uint32_t` | uniform | std::sort | 1008.83 | 75.60 | 100.88 | 0.00 |
| `uint32_t` | uniform | pdqsort | 529.93 | 2.79 | 52.99 | 0.00 |
| `uint32_t` | uniform | Quicksort (cutoff=16) | 1132.13 | 80.62 | 113.21 | 0.00 |
| `uint32_t` | uniform | Quicksort (no cutoff) | 1213.08 | 29.98 | 121.31 | 0.00 |
| `uint32_t` | uniform | LSD Radix Sort (8-bit) | 246.96 | 3.23 | 24.70 | 38.15 |
| `uint32_t` | nearly_sorted_1pct | std::sort | 300.08 | 24.12 | 30.01 | 0.00 |
| `uint32_t` | nearly_sorted_1pct | pdqsort | 288.60 | 17.86 | 28.86 | 0.00 |
| `uint32_t` | nearly_sorted_1pct | Quicksort (cutoff=16) | 238.69 | 10.21 | 23.87 | 0.00 |
| `uint32_t` | nearly_sorted_1pct | Quicksort (no cutoff) | 299.52 | 4.99 | 29.95 | 0.00 |
| `uint32_t` | nearly_sorted_1pct | LSD Radix Sort (8-bit) | 396.07 | 13.98 | 39.61 | 38.15 |
| `uint32_t` | nearly_sorted_5pct | std::sort | 466.66 | 56.14 | 46.67 | 0.00 |
| `uint32_t` | nearly_sorted_5pct | pdqsort | 384.26 | 44.83 | 38.43 | 0.00 |
| `uint32_t` | nearly_sorted_5pct | Quicksort (cutoff=16) | 381.59 | 28.97 | 38.16 | 0.00 |
| `uint32_t` | nearly_sorted_5pct | Quicksort (no cutoff) | 419.99 | 7.13 | 42.00 | 0.00 |
| `uint32_t` | nearly_sorted_5pct | LSD Radix Sort (8-bit) | 370.46 | 4.09 | 37.05 | 38.15 |
| `uint32_t` | high_duplicates | std::sort | 420.66 | 7.20 | 42.07 | 0.00 |
| `uint32_t` | high_duplicates | pdqsort | 225.42 | 1.19 | 22.54 | 0.00 |
| `uint32_t` | high_duplicates | Quicksort (cutoff=16) | 455.59 | 129.20 | 45.56 | 0.00 |
| `uint32_t` | high_duplicates | Quicksort (no cutoff) | 519.41 | 102.95 | 51.94 | 0.00 |
| `uint32_t` | high_duplicates | LSD Radix Sort (8-bit) | 242.63 | 7.90 | 24.26 | 38.15 |
| `uint32_t` | zipfian | std::sort | 604.70 | 14.00 | 60.47 | 0.00 |
| `uint32_t` | zipfian | pdqsort | 307.26 | 4.28 | 30.73 | 0.00 |
| `uint32_t` | zipfian | Quicksort (cutoff=16) | 670.10 | 33.86 | 67.01 | 0.00 |
| `uint32_t` | zipfian | Quicksort (no cutoff) | 728.83 | 15.05 | 72.88 | 0.00 |
| `uint32_t` | zipfian | LSD Radix Sort (8-bit) | 247.68 | 4.44 | 24.77 | 38.15 |
| `uint32_t` | reverse_sorted | std::sort | 206.63 | 3.20 | 20.66 | 0.00 |
| `uint32_t` | reverse_sorted | pdqsort | 170.91 | 105.55 | 17.09 | 0.00 |
| `uint32_t` | reverse_sorted | Quicksort (cutoff=16) | 148.58 | 46.93 | 14.86 | 0.00 |
| `uint32_t` | reverse_sorted | Quicksort (no cutoff) | 276.91 | 5.19 | 27.69 | 0.00 |
| `uint32_t` | reverse_sorted | LSD Radix Sort (8-bit) | 413.88 | 10.05 | 41.39 | 38.15 |
| `uint64_t` | uniform | std::sort | 1143.86 | 15.07 | 114.39 | 0.00 |
| `uint64_t` | uniform | pdqsort | 678.58 | 18.55 | 67.86 | 0.00 |
| `uint64_t` | uniform | Quicksort (cutoff=16) | 1188.96 | 30.03 | 118.90 | 0.00 |
| `uint64_t` | uniform | Quicksort (no cutoff) | 1298.38 | 68.73 | 129.84 | 0.00 |
| `uint64_t` | uniform | LSD Radix Sort (8-bit) | 697.27 | 9.83 | 69.73 | 76.29 |
| `uint64_t` | nearly_sorted_1pct | std::sort | 363.79 | 1.19 | 36.38 | 0.00 |
| `uint64_t` | nearly_sorted_1pct | pdqsort | 441.54 | 10.18 | 44.15 | 0.00 |
| `uint64_t` | nearly_sorted_1pct | Quicksort (cutoff=16) | 273.32 | 3.19 | 27.33 | 0.00 |
| `uint64_t` | nearly_sorted_1pct | Quicksort (no cutoff) | 314.39 | 78.38 | 31.44 | 0.00 |
| `uint64_t` | nearly_sorted_1pct | LSD Radix Sort (8-bit) | 761.08 | 37.84 | 76.11 | 76.29 |
| `uint64_t` | nearly_sorted_5pct | std::sort | 464.41 | 3.40 | 46.44 | 0.00 |
| `uint64_t` | nearly_sorted_5pct | pdqsort | 446.61 | 5.07 | 44.66 | 0.00 |
| `uint64_t` | nearly_sorted_5pct | Quicksort (cutoff=16) | 382.44 | 6.71 | 38.24 | 0.00 |
| `uint64_t` | nearly_sorted_5pct | Quicksort (no cutoff) | 462.51 | 8.43 | 46.25 | 0.00 |
| `uint64_t` | nearly_sorted_5pct | LSD Radix Sort (8-bit) | 760.48 | 4.75 | 76.05 | 76.29 |
| `uint64_t` | high_duplicates | std::sort | 489.08 | 6.84 | 48.91 | 0.00 |
| `uint64_t` | high_duplicates | pdqsort | 268.04 | 3.60 | 26.80 | 0.00 |
| `uint64_t` | high_duplicates | Quicksort (cutoff=16) | 516.47 | 4.52 | 51.65 | 0.00 |
| `uint64_t` | high_duplicates | Quicksort (no cutoff) | 609.30 | 23.64 | 60.93 | 0.00 |
| `uint64_t` | high_duplicates | LSD Radix Sort (8-bit) | 664.79 | 57.87 | 66.48 | 76.29 |
| `uint64_t` | zipfian | std::sort | 716.67 | 38.80 | 71.67 | 0.00 |
| `uint64_t` | zipfian | pdqsort | 412.95 | 16.01 | 41.30 | 0.00 |
| `uint64_t` | zipfian | Quicksort (cutoff=16) | 766.56 | 22.69 | 76.66 | 0.00 |
| `uint64_t` | zipfian | Quicksort (no cutoff) | 919.94 | 32.47 | 91.99 | 0.00 |
| `uint64_t` | zipfian | LSD Radix Sort (8-bit) | 448.13 | 46.08 | 44.81 | 76.29 |
| `uint64_t` | reverse_sorted | std::sort | 278.92 | 36.93 | 27.89 | 0.00 |
| `uint64_t` | reverse_sorted | pdqsort | 179.24 | 22.15 | 17.92 | 0.00 |
| `uint64_t` | reverse_sorted | Quicksort (cutoff=16) | 260.73 | 57.06 | 26.07 | 0.00 |
| `uint64_t` | reverse_sorted | Quicksort (no cutoff) | 330.39 | 31.86 | 33.04 | 0.00 |
| `uint64_t` | reverse_sorted | LSD Radix Sort (8-bit) | 653.96 | 101.02 | 65.40 | 76.29 |

## Peak Auxiliary Heap Memory by Size

| Key Type | N | std::sort | pdqsort | Quicksort (cutoff=16) | Quicksort (no cutoff) | LSD Radix Sort (8-bit) |
|---|---:|---:|---:|---:|---:|---:|
| `uint32_t` | 10,000 | 0 B | 0 B | 0 B | 0 B | 40,000 B |
| `uint32_t` | 100,000 | 0 B | 0 B | 0 B | 0 B | 400,000 B |
| `uint32_t` | 1,000,000 | 0 B | 0 B | 0 B | 0 B | 4,000,000 B |
| `uint32_t` | 10,000,000 | 0 B | 0 B | 0 B | 0 B | 40,000,000 B |
| `uint64_t` | 10,000 | 0 B | 0 B | 0 B | 0 B | 80,000 B |
| `uint64_t` | 100,000 | 0 B | 0 B | 0 B | 0 B | 800,000 B |
| `uint64_t` | 1,000,000 | 0 B | 0 B | 0 B | 0 B | 8,000,000 B |
| `uint64_t` | 10,000,000 | 0 B | 0 B | 0 B | 0 B | 80,000,000 B |
