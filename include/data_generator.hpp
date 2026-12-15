#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace sorting {

enum class Distribution {
    Uniform,
    NearlySorted1Pct,
    NearlySorted5Pct,
    HighDuplicates,
    Zipfian,
    ReverseSorted
};

enum class SeedSplit {
    Eval,
    Tuning
};

inline std::string to_string(Distribution dist) {
    switch (dist) {
        case Distribution::Uniform: return "uniform";
        case Distribution::NearlySorted1Pct: return "nearly_sorted_1pct";
        case Distribution::NearlySorted5Pct: return "nearly_sorted_5pct";
        case Distribution::HighDuplicates: return "high_duplicates";
        case Distribution::Zipfian: return "zipfian";
        case Distribution::ReverseSorted: return "reverse_sorted";
    }
    throw std::invalid_argument("Unknown distribution");
}

inline const std::vector<Distribution>& all_distributions() {
    static const std::vector<Distribution> dists = {
        Distribution::Uniform,
        Distribution::NearlySorted1Pct,
        Distribution::NearlySorted5Pct,
        Distribution::HighDuplicates,
        Distribution::Zipfian,
        Distribution::ReverseSorted
    };
    return dists;
}

inline std::uint64_t get_seed(SeedSplit split, Distribution dist) {
    constexpr std::uint64_t eval_base = 0x534F52544556414CULL;   // "SORTEVAL"
    constexpr std::uint64_t tuning_base = 0x534F525454554E45ULL; // "SORTTUNE"
    const std::uint64_t base = (split == SeedSplit::Eval) ? eval_base : tuning_base;
    return base ^ (static_cast<std::uint64_t>(dist) * 0x9E3779B97F4A7C15ULL);
}

template <typename T>
inline std::vector<T> generate_data(Distribution dist,
                                    std::size_t n,
                                    SeedSplit split = SeedSplit::Eval) {
    std::vector<T> data(n);
    if (n == 0) return data;

    std::mt19937_64 rng(get_seed(split, dist));

    switch (dist) {
        case Distribution::Uniform: {
            std::uniform_int_distribution<T> udist(
                0, std::numeric_limits<T>::max());
            for (std::size_t i = 0; i < n; ++i) {
                data[i] = udist(rng);
            }
            break;
        }

        case Distribution::NearlySorted1Pct:
        case Distribution::NearlySorted5Pct: {
            for (std::size_t i = 0; i < n; ++i) {
                data[i] = static_cast<T>(i);
            }
            if (n >= 2) {
                const double frac = (dist == Distribution::NearlySorted1Pct) ? 0.01 : 0.05;
                const std::size_t swaps = std::max<std::size_t>(
                    1, static_cast<std::size_t>(std::llround(frac * static_cast<double>(n))));
                std::uniform_int_distribution<std::size_t> idx_dist(0, n - 1);
                for (std::size_t s = 0; s < swaps; ++s) {
                    const std::size_t i = idx_dist(rng);
                    const std::size_t j = idx_dist(rng);
                    std::swap(data[i], data[j]);
                }
            }
            break;
        }

        case Distribution::HighDuplicates: {
            constexpr std::size_t num_unique = 10;
            std::vector<T> palette;
            palette.reserve(num_unique);
            std::uniform_int_distribution<T> key_dist(
                0, std::numeric_limits<T>::max());
            while (palette.size() < num_unique) {
                T candidate = key_dist(rng);
                if (std::find(palette.begin(), palette.end(), candidate) == palette.end()) {
                    palette.push_back(candidate);
                }
            }
            std::uniform_int_distribution<std::size_t> pick(0, num_unique - 1);
            for (std::size_t i = 0; i < n; ++i) {
                data[i] = palette[pick(rng)];
            }
            break;
        }

        case Distribution::Zipfian: {
            // Exact rejection-inversion sampling for discrete Zipf(K=n, alpha=1.2)
            constexpr double alpha = 1.2;
            constexpr double one_minus_alpha = 1.0 - alpha; // -0.2
            constexpr double alpha_minus_one = alpha - 1.0; //  0.2
            const double k_min_pow = std::pow(static_cast<double>(n), one_minus_alpha);
            const double area1 = 1.0;
            const double area2 = (1.0 - k_min_pow) / alpha_minus_one;
            const double total_area = area1 + area2;

            std::uniform_real_distribution<double> u_dist(0.0, total_area);
            std::uniform_real_distribution<double> v_dist(0.0, 1.0);

            for (std::size_t i = 0; i < n; ++i) {
                while (true) {
                    const double u = u_dist(rng);
                    if (u <= area1) {
                        data[i] = static_cast<T>(0);
                        break;
                    }
                    const double u_prime = u - area1;
                    const double base = std::max(k_min_pow, 1.0 - alpha_minus_one * u_prime);
                    const double x = std::pow(base, 1.0 / one_minus_alpha);
                    std::size_t k = static_cast<std::size_t>(std::ceil(x));
                    if (k < 2) k = 2;
                    if (k > n) k = n;

                    const double v = v_dist(rng);
                    const double accept_prob = std::pow(x / static_cast<double>(k), alpha);
                    if (v <= accept_prob) {
                        data[i] = static_cast<T>(k - 1);
                        break;
                    }
                }
            }
            break;
        }

        case Distribution::ReverseSorted: {
            for (std::size_t i = 0; i < n; ++i) {
                data[i] = static_cast<T>(n - 1 - i);
            }
            break;
        }
    }

    return data;
}

} // namespace sorting
