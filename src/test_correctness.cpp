#include "algorithms.hpp"
#include "data_generator.hpp"

#include <algorithm>
#include <cstdint>
#include <functional>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {

template <typename T>
struct AlgoEntry {
    std::string name;
    std::function<void(std::vector<T>&)> fn;
};

template <typename T>
std::vector<AlgoEntry<T>> get_algorithms() {
    return {
        {"std_sort", [](std::vector<T>& arr) { sorting::std_sort(arr); }},
        {"pdqsort", [](std::vector<T>& arr) { sorting::pdqsort(arr); }},
        {"quicksort_baseline", [](std::vector<T>& arr) { sorting::quicksort_baseline(arr); }},
        {"quicksort_no_cutoff", [](std::vector<T>& arr) { sorting::quicksort_no_cutoff(arr); }},
        {"radix_sort_lsd", [](std::vector<T>& arr) { sorting::radix_sort_lsd(arr); }},
        {"quicksort_thresh_4", [](std::vector<T>& arr) { sorting::quicksort_baseline(arr, 4); }},
        {"quicksort_thresh_8", [](std::vector<T>& arr) { sorting::quicksort_baseline(arr, 8); }},
        {"quicksort_thresh_32", [](std::vector<T>& arr) { sorting::quicksort_baseline(arr, 32); }},
        {"quicksort_thresh_64", [](std::vector<T>& arr) { sorting::quicksort_baseline(arr, 64); }}
    };
}

template <typename T>
bool check_case(const std::string& type_name,
                const std::string& case_name,
                const std::vector<T>& input,
                int& total_checks,
                int& failed_checks) {
    std::vector<T> expected = input;
    std::sort(expected.begin(), expected.end());

    bool all_ok = true;
    for (const auto& algo : get_algorithms<T>()) {
        ++total_checks;
        std::vector<T> actual = input;
        algo.fn(actual);
        if (actual != expected) {
            ++failed_checks;
            all_ok = false;
            std::cerr << "[FAIL] type=" << type_name
                      << " algo=" << algo.name
                      << " case=" << case_name
                      << " (n=" << input.size() << ")\n";
        }
    }
    return all_ok;
}

template <typename T>
void run_suite(const std::string& type_name, int& total_checks, int& failed_checks) {
    std::cout << "=== Running correctness suite for " << type_name << " ===\n";

    auto report = [&](const std::string& case_name, const std::vector<T>& input) {
        bool ok = check_case(type_name, case_name, input, total_checks, failed_checks);
        std::cout << (ok ? "[PASS] " : "[FAIL] ")
                  << type_name << " | " << case_name
                  << " (n=" << input.size() << ")\n";
    };

    // Edge cases
    report("empty", {});
    report("size_1", {static_cast<T>(42)});
    report("size_2_sorted", {static_cast<T>(1), static_cast<T>(2)});
    report("size_2_reverse", {static_cast<T>(2), static_cast<T>(1)});
    report("size_2_equal", {static_cast<T>(7), static_cast<T>(7)});

    report("size_3_perm_1", {1, 2, 3});
    report("size_3_perm_2", {1, 3, 2});
    report("size_3_perm_3", {2, 1, 3});
    report("size_3_perm_4", {2, 3, 1});
    report("size_3_perm_5", {3, 1, 2});
    report("size_3_perm_6", {3, 2, 1});
    report("size_3_dups", {5, 1, 5});

    // High-bit / extreme unsigned values (verifies MSB handling in radix sort)
    const T mx = std::numeric_limits<T>::max();
    const T msb = static_cast<T>(1) << (sizeof(T) * 8 - 1);
    report("extreme_values", {mx, 0, msb, static_cast<T>(msb - 1), static_cast<T>(msb + 1), 1, mx, 0});

    // All-equal, already sorted, reverse sorted across multiple sizes
    for (std::size_t n : {std::size_t{10}, std::size_t{24}, std::size_t{128}, std::size_t{1000}, std::size_t{10000}}) {
        std::vector<T> all_eq(n, static_cast<T>(99));
        report("all_equal_" + std::to_string(n), all_eq);

        std::vector<T> sorted(n);
        for (std::size_t i = 0; i < n; ++i) sorted[i] = static_cast<T>(i);
        report("already_sorted_" + std::to_string(n), sorted);

        std::vector<T> rev(n);
        for (std::size_t i = 0; i < n; ++i) rev[i] = static_cast<T>(n - 1 - i);
        report("reverse_sorted_" + std::to_string(n), rev);
    }

    // Boundary sizes around pdqsort thresholds (24, 128) and random sizes 100..100,000
    const std::vector<std::size_t> sizes = {23, 24, 25, 100, 127, 128, 129, 1000, 10000, 100000};
    for (std::size_t n : sizes) {
        for (sorting::Distribution dist : sorting::all_distributions()) {
            auto data = sorting::generate_data<T>(dist, n, sorting::SeedSplit::Eval);
            report(sorting::to_string(dist) + "_" + std::to_string(n), data);
        }
    }
}

} // namespace

int main() {
    int total_checks = 0;
    int failed_checks = 0;

    run_suite<std::uint32_t>("uint32_t", total_checks, failed_checks);
    run_suite<std::uint64_t>("uint64_t", total_checks, failed_checks);

    std::cout << "\nSummary: " << (total_checks - failed_checks) << "/" << total_checks
              << " checks passed.\n";

    if (failed_checks > 0) {
        std::cerr << "RESULT: FAIL (" << failed_checks << " failures)\n";
        return 1;
    }

    std::cout << "RESULT: PASS\n";
    return 0;
}
