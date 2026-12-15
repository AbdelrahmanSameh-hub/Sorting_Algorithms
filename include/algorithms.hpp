#pragma once

#include "pdqsort.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <utility>
#include <vector>

namespace sorting {

namespace detail {

template <typename T>
inline void insertion_sort_range(T* data, std::size_t low, std::size_t high) {
    for (std::size_t i = low + 1; i <= high; ++i) {
        T key = std::move(data[i]);
        std::size_t j = i;
        while (j > low && key < data[j - 1]) {
            data[j] = std::move(data[j - 1]);
            --j;
        }
        data[j] = std::move(key);
    }
}

template <typename T>
inline void quicksort_impl(T* data, std::size_t low, std::size_t high, std::size_t threshold) {
    while (low < high) {
        const std::size_t len = high - low + 1;
        if (len <= threshold) {
            if (len > 1) {
                insertion_sort_range(data, low, high);
            }
            return;
        }

        // Median-of-three pivot selection
        const std::size_t mid = low + (high - low) / 2;
        if (data[mid] < data[low]) std::swap(data[low], data[mid]);
        if (data[high] < data[low]) std::swap(data[low], data[high]);
        if (data[high] < data[mid]) std::swap(data[mid], data[high]);
        const T pivot = data[mid];

        // Hoare partitioning over [low, high]
        std::size_t i = low;
        std::size_t j = high;
        while (true) {
            do { ++i; } while (data[i] < pivot);
            do { --j; } while (pivot < data[j]);
            if (i >= j) break;
            std::swap(data[i], data[j]);
        }

        // Recurse on smaller partition, loop on larger partition for O(log N) stack depth
        const std::size_t left_len = j - low + 1;
        const std::size_t right_len = high - j;
        if (left_len < right_len) {
            if (low < j) {
                quicksort_impl(data, low, j, threshold);
            }
            low = j + 1;
        } else {
            if (j + 1 < high) {
                quicksort_impl(data, j + 1, high, threshold);
            }
            high = j;
        }
    }
}

} // namespace detail

template <typename T>
inline void quicksort_baseline(std::vector<T>& arr, std::size_t threshold = 16) {
    if (arr.size() <= 1) return;
    const std::size_t effective_threshold = (threshold < 1) ? 1 : threshold;
    detail::quicksort_impl(arr.data(), 0, arr.size() - 1, effective_threshold);
}

template <typename T>
inline void quicksort_no_cutoff(std::vector<T>& arr) {
    quicksort_baseline(arr, 1);
}

template <typename T>
inline void radix_sort_lsd(std::vector<T>& arr) {
    static_assert(std::is_same_v<T, std::uint32_t> || std::is_same_v<T, std::uint64_t>,
                  "radix_sort_lsd supports only uint32_t and uint64_t");

    const std::size_t n = arr.size();
    if (n <= 1) return;

    constexpr std::size_t num_passes = sizeof(T);
    constexpr std::size_t radix = 256;

    // Precompute byte histograms for all passes in a single scan
    std::array<std::array<std::size_t, radix>, num_passes> counts{};
    const T* raw = arr.data();
    for (std::size_t i = 0; i < n; ++i) {
        const T val = raw[i];
        for (std::size_t p = 0; p < num_passes; ++p) {
            ++counts[p][static_cast<std::size_t>((val >> (p * 8)) & 0xFFu)];
        }
    }

    // Allocate a single auxiliary buffer and reuse across all passes
    std::vector<T> buffer(n);
    T* src = arr.data();
    T* dst = buffer.data();

    for (std::size_t p = 0; p < num_passes; ++p) {
        std::array<std::size_t, radix> offsets{};
        std::size_t running = 0;
        for (std::size_t b = 0; b < radix; ++b) {
            offsets[b] = running;
            running += counts[p][b];
        }

        const unsigned shift = static_cast<unsigned>(p * 8);
        for (std::size_t i = 0; i < n; ++i) {
            const T val = src[i];
            const std::size_t bucket = static_cast<std::size_t>((val >> shift) & 0xFFu);
            dst[offsets[bucket]++] = val;
        }

        std::swap(src, dst);
    }
    // num_passes is even (4 for uint32_t, 8 for uint64_t), so final result is in arr.data().
}

template <typename T>
inline void std_sort(std::vector<T>& arr) {
    std::sort(arr.begin(), arr.end());
}

template <typename T>
inline void pdqsort(std::vector<T>& arr) {
    pdq::pdqsort(arr.begin(), arr.end());
}

} // namespace sorting
