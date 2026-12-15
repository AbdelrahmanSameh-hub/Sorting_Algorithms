#include "algorithms.hpp"
#include "data_generator.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <malloc.h>
#endif

namespace memtrack {

struct Slot {
    void* ptr = nullptr;
    std::size_t size = 0;
    bool used = false;
};

constexpr std::size_t kMaxSlots = 4096;
inline bool active = false;
inline std::size_t current_bytes = 0;
inline std::size_t peak_bytes = 0;
inline std::array<Slot, kMaxSlots> slots{};

inline void reset() noexcept {
    current_bytes = 0;
    peak_bytes = 0;
    for (auto& s : slots) {
        s.used = false;
        s.ptr = nullptr;
        s.size = 0;
    }
}

inline void record_alloc(void* p, std::size_t sz) noexcept {
    if (!active || p == nullptr) return;
    for (auto& s : slots) {
        if (!s.used) {
            s.ptr = p;
            s.size = sz;
            s.used = true;
            break;
        }
    }
    current_bytes += sz;
    if (current_bytes > peak_bytes) {
        peak_bytes = current_bytes;
    }
}

inline void record_free(void* p) noexcept {
    if (!active || p == nullptr) return;
    for (auto& s : slots) {
        if (s.used && s.ptr == p) {
            current_bytes = (current_bytes >= s.size) ? (current_bytes - s.size) : 0;
            s.used = false;
            s.ptr = nullptr;
            s.size = 0;
            return;
        }
    }
}

} // namespace memtrack

void* operator new(std::size_t sz) {
    if (sz == 0) sz = 1;
    void* p = std::malloc(sz);
    if (!p) throw std::bad_alloc();
    memtrack::record_alloc(p, sz);
    return p;
}

void* operator new[](std::size_t sz) {
    return ::operator new(sz);
}

void operator delete(void* ptr) noexcept {
    memtrack::record_free(ptr);
    std::free(ptr);
}

void operator delete(void* ptr, std::size_t) noexcept {
    ::operator delete(ptr);
}

void operator delete[](void* ptr) noexcept {
    ::operator delete(ptr);
}

void operator delete[](void* ptr, std::size_t) noexcept {
    ::operator delete(ptr);
}

#ifdef __cpp_aligned_new
void* operator new(std::size_t sz, std::align_val_t al) {
    if (sz == 0) sz = 1;
    std::size_t align = static_cast<std::size_t>(al);
    if (align < sizeof(void*)) align = sizeof(void*);
#ifdef _WIN32
    void* p = _aligned_malloc(sz, align);
#else
    std::size_t rounded = ((sz + align - 1) / align) * align;
    void* p = std::aligned_alloc(align, rounded);
#endif
    if (!p) throw std::bad_alloc();
    memtrack::record_alloc(p, sz);
    return p;
}

void* operator new[](std::size_t sz, std::align_val_t al) {
    return ::operator new(sz, al);
}

void operator delete(void* ptr, std::align_val_t) noexcept {
    memtrack::record_free(ptr);
#ifdef _WIN32
    _aligned_free(ptr);
#else
    std::free(ptr);
#endif
}

void operator delete(void* ptr, std::size_t, std::align_val_t al) noexcept {
    ::operator delete(ptr, al);
}

void operator delete[](void* ptr, std::align_val_t al) noexcept {
    ::operator delete(ptr, al);
}

void operator delete[](void* ptr, std::size_t, std::align_val_t al) noexcept {
    ::operator delete(ptr, al);
}
#endif

namespace {

constexpr int kWarmupIters = 2;
constexpr int kTimedIters = 10;

struct Stats {
    double median_ms = 0.0;
    double iqr_ms = 0.0;
    double ns_per_elem = 0.0;
    std::size_t peak_aux_bytes = 0;
};

template <typename T>
struct NamedAlgo {
    std::string name;
    std::function<void(std::vector<T>&)> fn;
};

template <typename T>
std::vector<NamedAlgo<T>> get_benchmark_algos() {
    return {
        {"std_sort", [](std::vector<T>& arr) { sorting::std_sort(arr); }},
        {"pdqsort", [](std::vector<T>& arr) { sorting::pdqsort(arr); }},
        {"quicksort_baseline", [](std::vector<T>& arr) { sorting::quicksort_baseline(arr); }},
        {"quicksort_no_cutoff", [](std::vector<T>& arr) { sorting::quicksort_no_cutoff(arr); }},
        {"radix_sort_lsd", [](std::vector<T>& arr) { sorting::radix_sort_lsd(arr); }}
    };
}

template <typename T, typename SortFn>
Stats measure_algorithm(const std::vector<T>& base_data, SortFn&& sort_fn) {
    const std::size_t n = base_data.size();
    std::vector<T> work(n);

    // Measure peak auxiliary heap allocation in a dedicated pass
    std::copy(base_data.begin(), base_data.end(), work.begin());
    memtrack::reset();
    memtrack::active = true;
    sort_fn(work);
    memtrack::active = false;
    const std::size_t peak_aux_bytes = memtrack::peak_bytes;

    if (!std::is_sorted(work.begin(), work.end())) {
        throw std::runtime_error("Sorting verification failed during benchmark!");
    }

    // Warm-up iterations (excluded from timing)
    for (int w = 0; w < kWarmupIters; ++w) {
        std::copy(base_data.begin(), base_data.end(), work.begin());
        sort_fn(work);
    }

    // Timed iterations (data generation and copying excluded from timing)
    std::array<double, kTimedIters> times_ms{};
    for (int it = 0; it < kTimedIters; ++it) {
        std::copy(base_data.begin(), base_data.end(), work.begin());
        const auto t0 = std::chrono::steady_clock::now();
        sort_fn(work);
        const auto t1 = std::chrono::steady_clock::now();
        times_ms[static_cast<std::size_t>(it)] =
            std::chrono::duration<double, std::milli>(t1 - t0).count();
    }

    std::sort(times_ms.begin(), times_ms.end());
    // Median of 10 sorted observations
    const double median_ms = 0.5 * (times_ms[4] + times_ms[5]);
    // Linear-interpolated Q1 (p=0.25 -> idx 2.25) and Q3 (p=0.75 -> idx 6.75)
    const double q1 = times_ms[2] + 0.25 * (times_ms[3] - times_ms[2]);
    const double q3 = times_ms[6] + 0.75 * (times_ms[7] - times_ms[6]);
    const double iqr_ms = q3 - q1;
    const double ns_per_elem = (median_ms * 1.0e6) / static_cast<double>(n);

    return Stats{median_ms, iqr_ms, ns_per_elem, peak_aux_bytes};
}

template <typename T>
void run_eval_for_type(const std::string& key_type,
                       const std::vector<std::size_t>& sizes,
                       std::ofstream& out) {
    const auto algos = get_benchmark_algos<T>();
    for (std::size_t n : sizes) {
        for (sorting::Distribution dist : sorting::all_distributions()) {
            const std::string dist_name = sorting::to_string(dist);
            const auto base_data = sorting::generate_data<T>(dist, n, sorting::SeedSplit::Eval);

            for (const auto& algo : algos) {
                std::cout << "[eval] key=" << key_type
                          << " N=" << n
                          << " dist=" << dist_name
                          << " algo=" << algo.name << " ... " << std::flush;

                const Stats st = measure_algorithm(base_data, algo.fn);

                std::cout << std::fixed << std::setprecision(3)
                          << st.median_ms << " ms (" << st.ns_per_elem << " ns/elem, "
                          << st.peak_aux_bytes << " B aux)\n";

                out << key_type << ','
                    << algo.name << ','
                    << dist_name << ','
                    << n << ','
                    << std::fixed << std::setprecision(6) << st.median_ms << ','
                    << std::fixed << std::setprecision(6) << st.iqr_ms << ','
                    << std::fixed << std::setprecision(4) << st.ns_per_elem << ','
                    << st.peak_aux_bytes << '\n';
                out.flush();
            }
        }
    }
}

template <typename T>
void run_tuning_for_type(const std::string& key_type,
                         const std::vector<std::size_t>& sizes,
                         const std::vector<std::size_t>& thresholds,
                         std::ofstream& out) {
    for (std::size_t n : sizes) {
        for (sorting::Distribution dist : sorting::all_distributions()) {
            const std::string dist_name = sorting::to_string(dist);
            const auto base_data = sorting::generate_data<T>(dist, n, sorting::SeedSplit::Tuning);

            for (std::size_t thresh : thresholds) {
                std::cout << "[tune] key=" << key_type
                          << " N=" << n
                          << " dist=" << dist_name
                          << " threshold=" << thresh << " ... " << std::flush;

                const Stats st = measure_algorithm(
                    base_data,
                    [thresh](std::vector<T>& arr) {
                        sorting::quicksort_baseline(arr, thresh);
                    });

                std::cout << std::fixed << std::setprecision(3)
                          << st.median_ms << " ms (" << st.ns_per_elem << " ns/elem)\n";

                out << key_type << ','
                    << thresh << ','
                    << dist_name << ','
                    << n << ','
                    << std::fixed << std::setprecision(6) << st.median_ms << ','
                    << std::fixed << std::setprecision(6) << st.iqr_ms << ','
                    << std::fixed << std::setprecision(4) << st.ns_per_elem << ','
                    << st.peak_aux_bytes << '\n';
                out.flush();
            }
        }
    }
}

void print_usage(const char* prog) {
    std::cout << "Usage: " << prog << " [--tune | --help]\n"
              << "  (default)  Run full evaluation benchmark and write results/benchmark_results.csv\n"
              << "  --tune     Run quicksort_baseline cutoff tuning {4,8,16,32,64} on tuning split\n"
              << "             and write results/tuning_results.csv\n"
              << "  --help     Show this help message\n";
}

} // namespace

int main(int argc, char** argv) {
    bool tune_mode = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--tune") {
            tune_mode = true;
        } else if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            return 0;
        } else {
            std::cerr << "Unknown argument: " << arg << '\n';
            print_usage(argv[0]);
            return 1;
        }
    }

    std::filesystem::create_directories("results");

    const std::vector<std::size_t> sizes = {
        10'000ULL,
        100'000ULL,
        1'000'000ULL,
        10'000'000ULL
    };

    if (tune_mode) {
        const std::string out_path = "results/tuning_results.csv";
        std::ofstream out(out_path, std::ios::trunc);
        if (!out) {
            std::cerr << "Failed to open " << out_path << " for writing\n";
            return 1;
        }
        out << "key_type,threshold,distribution,N,median_ms,iqr_ms,ns_per_elem,peak_aux_bytes\n";

        const std::vector<std::size_t> thresholds = {4, 8, 16, 32, 64};
        run_tuning_for_type<std::uint32_t>("uint32_t", sizes, thresholds, out);
        run_tuning_for_type<std::uint64_t>("uint64_t", sizes, thresholds, out);
        std::cout << "Tuning results written to " << out_path << '\n';
    } else {
        const std::string out_path = "results/benchmark_results.csv";
        std::ofstream out(out_path, std::ios::trunc);
        if (!out) {
            std::cerr << "Failed to open " << out_path << " for writing\n";
            return 1;
        }
        out << "key_type,algorithm,distribution,N,median_ms,iqr_ms,ns_per_elem,peak_aux_bytes\n";

        run_eval_for_type<std::uint32_t>("uint32_t", sizes, out);
        run_eval_for_type<std::uint64_t>("uint64_t", sizes, out);
        std::cout << "Benchmark results written to " << out_path << '\n';
    }

    return 0;
}
