# Distribution Performance Analysis:

LSD Radix Sort maintains stable throughput and cost across all input distributions, demonstrating consistent performance regardless of key arrangement.

Quicksort variants: note how pdqsort outperforms the naive quicksort on patterned data, and why removing the cutoff slows down the baseline on nearly sorted inputs.

# Scaling Behavior and Asymptotic Complexity : 

All algorithms exhibit parallel linear scaling slopes on the log-log plot, confirming their theoretical computational complexity, with LSD Radix Sort maintaining a consistent execution time advantage due to its $O(N)$ linearity. 

Increasing key width to 64 bits doubles the required passes for LSD Radix Sort, increasing memory bandwidth pressure and narrowing its performance advantage over comparison-based algorithms.