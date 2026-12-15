#!/usr/bin/env python3
"""
Statistical analysis and publication-quality plotting for Sorting in Practice.

Reads results/benchmark_results.csv (and optionally results/tuning_results.csv),
runs Wilcoxon signed-rank tests comparing pdqsort and radix_sort_lsd against
std_sort, generates scaling and 10M distribution plots, and saves a Markdown
summary to results/summary_table.md.
"""

from __future__ import annotations

import os
import sys
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
import pandas as pd
from scipy.stats import wilcoxon

ALGO_ORDER = [
    "std_sort",
    "pdqsort",
    "quicksort_baseline",
    "quicksort_no_cutoff",
    "radix_sort_lsd",
]

ALGO_LABELS = {
    "std_sort": "std::sort",
    "pdqsort": "pdqsort",
    "quicksort_baseline": "Quicksort (cutoff=16)",
    "quicksort_no_cutoff": "Quicksort (no cutoff)",
    "radix_sort_lsd": "LSD Radix Sort (8-bit)",
}

ALGO_COLORS = {
    "std_sort": "#0072B2",
    "pdqsort": "#009E73",
    "quicksort_baseline": "#E69F00",
    "quicksort_no_cutoff": "#D55E00",
    "radix_sort_lsd": "#CC79A7",
}

ALGO_MARKERS = {
    "std_sort": "o",
    "pdqsort": "s",
    "quicksort_baseline": "^",
    "quicksort_no_cutoff": "v",
    "radix_sort_lsd": "D",
}

DIST_ORDER = [
    "uniform",
    "nearly_sorted_1pct",
    "nearly_sorted_5pct",
    "high_duplicates",
    "zipfian",
    "reverse_sorted",
]

DIST_LABELS = {
    "uniform": "Uniform Random",
    "nearly_sorted_1pct": "Nearly Sorted (1% Swaps)",
    "nearly_sorted_5pct": "Nearly Sorted (5% Swaps)",
    "high_duplicates": "High Duplicates (10 Keys)",
    "zipfian": "Zipfian (alpha = 1.2)",
    "reverse_sorted": "Reverse Sorted",
}


def configure_matplotlib() -> None:
    plt.rcParams.update({
        "font.family": "sans-serif",
        "font.size": 10,
        "axes.titlesize": 11,
        "axes.titleweight": "bold",
        "axes.labelsize": 10,
        "xtick.labelsize": 9,
        "ytick.labelsize": 9,
        "legend.fontsize": 9,
        "figure.titlesize": 13,
        "figure.titleweight": "bold",
        "axes.spines.top": False,
        "axes.spines.right": False,
        "axes.grid": True,
        "grid.alpha": 0.3,
        "grid.linestyle": "--",
        "savefig.dpi": 300,
        "savefig.bbox": "tight",
    })


def safe_wilcoxon(x: np.ndarray, y: np.ndarray) -> tuple[float, float]:
    """Run two-sided Wilcoxon signed-rank test on paired arrays x and y."""
    diff = x - y
    if np.all(diff == 0):
        return 0.0, 1.0
    res = wilcoxon(x, y, zero_method="wilcox", alternative="two-sided")
    return float(res.statistic), float(res.pvalue)


def compute_wilcoxon_table(df: pd.DataFrame) -> pd.DataFrame:
    """Compare pdqsort and radix_sort_lsd against std_sort across paired configs."""
    pivoted = df.pivot(
        index=["key_type", "distribution", "N"],
        columns="algorithm",
        values="median_ms",
    ).dropna(subset=["std_sort"])

    rows = []
    scopes = [("All (32-bit + 64-bit)", pivoted)]
    for kt in ["uint32_t", "uint64_t"]:
        sub = pivoted.loc[pivoted.index.get_level_values("key_type") == kt]
        if not sub.empty:
            scopes.append((kt, sub))

    for scope_name, sub_df in scopes:
        for algo in ["pdqsort", "radix_sort_lsd"]:
            if algo not in sub_df.columns:
                continue
            valid = sub_df[["std_sort", algo]].dropna()
            if valid.empty:
                continue
            baseline = valid["std_sort"].to_numpy()
            target = valid[algo].to_numpy()
            stat, pval = safe_wilcoxon(target, baseline)
            speedups = baseline / target
            wins = int(np.sum(target < baseline))
            losses = int(np.sum(target > baseline))
            rows.append({
                "scope": scope_name,
                "comparison": f"{ALGO_LABELS[algo]} vs std::sort",
                "n_pairs": len(valid),
                "wilcoxon_stat": stat,
                "p_value": pval,
                "median_speedup": float(np.median(speedups)),
                "wins_losses": f"{wins} / {losses}",
            })
    return pd.DataFrame(rows)


def plot_scaling(df: pd.DataFrame, key_type: str, out_path: Path) -> None:
    sub = df[df["key_type"] == key_type].copy()
    if sub.empty:
        return

    fig, axes = plt.subplots(2, 3, figsize=(13.5, 8.0), sharex=True, sharey=False)
    axes_flat = axes.flatten()

    for idx, dist in enumerate(DIST_ORDER):
        ax = axes_flat[idx]
        dsub = sub[sub["distribution"] == dist]
        for algo in ALGO_ORDER:
            asub = dsub[dsub["algorithm"] == algo].sort_values("N")
            if asub.empty:
                continue
            ax.loglog(
                asub["N"],
                asub["median_ms"],
                marker=ALGO_MARKERS[algo],
                color=ALGO_COLORS[algo],
                linewidth=2.0,
                markersize=5.5,
                label=ALGO_LABELS[algo],
            )
        ax.set_title(DIST_LABELS[dist])
        if idx >= 3:
            ax.set_xlabel("Input Size (N)")
        if idx % 3 == 0:
            ax.set_ylabel("Median Runtime (ms)")
        ax.grid(True, which="both", linestyle="--", alpha=0.3)

    handles, labels = axes_flat[0].get_legend_handles_labels()
    fig.legend(
        handles,
        labels,
        loc="upper center",
        bbox_to_anchor=(0.5, 0.96),
        ncol=5,
        frameon=True,
        facecolor="white",
        edgecolor="#CCCCCC",
    )
    bit_label = "32-bit (uint32_t)" if key_type == "uint32_t" else "64-bit (uint64_t)"
    fig.suptitle(f"Sorting Runtime Scaling (Log-Log) — {bit_label}", y=1.01)
    fig.tight_layout(rect=[0.0, 0.0, 1.0, 0.92])
    fig.savefig(out_path)
    plt.close(fig)


def plot_distributions_10m(df: pd.DataFrame, out_path: Path) -> None:
    sub = df[df["N"] == 10_000_000].copy()
    if sub.empty:
        return

    fig, axes = plt.subplots(1, 2, figsize=(14.5, 5.8), sharey=False)
    key_types = ["uint32_t", "uint64_t"]
    titles = ["32-bit Keys (uint32_t, N = 10M)", "64-bit Keys (uint64_t, N = 10M)"]

    x = np.arange(len(DIST_ORDER))
    width = 0.16

    for panel_idx, (kt, title) in enumerate(zip(key_types, titles)):
        ax = axes[panel_idx]
        ksub = sub[sub["key_type"] == kt]
        for a_idx, algo in enumerate(ALGO_ORDER):
            asub = ksub[ksub["algorithm"] == algo].set_index("distribution")
            vals = [
                float(asub.loc[d, "ns_per_elem"]) if d in asub.index else 0.0
                for d in DIST_ORDER
            ]
            errs = [
                (float(asub.loc[d, "iqr_ms"]) * 1e6 / 10_000_000.0) if d in asub.index else 0.0
                for d in DIST_ORDER
            ]
            offset = (a_idx - (len(ALGO_ORDER) - 1) / 2.0) * width
            ax.bar(
                x + offset,
                vals,
                width=width,
                yerr=errs,
                capsize=2.5,
                color=ALGO_COLORS[algo],
                edgecolor="#222222",
                linewidth=0.5,
                label=ALGO_LABELS[algo],
            )

        ax.set_title(title)
        ax.set_xticks(x)
        ax.set_xticklabels(
            [
                "Uniform",
                "Nearly\n1% Swaps",
                "Nearly\n5% Swaps",
                "High\nDuplicates",
                "Zipfian\n(a=1.2)",
                "Reverse\nSorted",
            ]
        )
        ax.set_ylabel("Throughput Cost (ns / element)")
        ax.grid(True, axis="y", linestyle="--", alpha=0.35)

    handles, labels = axes[0].get_legend_handles_labels()
    fig.legend(
        handles,
        labels,
        loc="upper center",
        bbox_to_anchor=(0.5, 0.96),
        ncol=5,
        frameon=True,
        facecolor="white",
        edgecolor="#CCCCCC",
    )
    fig.suptitle("Algorithm Performance Across Input Distributions at N = 10,000,000", y=1.02)
    fig.tight_layout(rect=[0.0, 0.0, 1.0, 0.90])
    fig.savefig(out_path)
    plt.close(fig)


def format_p_value(p: float) -> str:
    if p < 1e-4:
        return f"{p:.2e}"
    return f"{p:.4f}"


def write_summary_markdown(
    df: pd.DataFrame,
    wilcoxon_df: pd.DataFrame,
    tuning_df: pd.DataFrame | None,
    out_path: Path,
) -> None:
    lines: list[str] = []
    lines.append("# Sorting in Practice — Benchmark Summary\n")

    lines.append("## Wilcoxon Signed-Rank Tests (vs. `std::sort`)\n")
    lines.append(
        "Paired across `(key_type, distribution, N)` median runtimes "
        "(two-sided test; speedup > 1.0 indicates faster than `std::sort`).\n"
    )
    lines.append(
        "| Scope | Comparison | Pairs | W-statistic | p-value | Median Speedup | Wins / Losses |"
    )
    lines.append("|---|---|---:|---:|---:|---:|---:|")
    for _, row in wilcoxon_df.iterrows():
        lines.append(
            f"| {row['scope']} | {row['comparison']} | {int(row['n_pairs'])} | "
            f"{row['wilcoxon_stat']:.1f} | {format_p_value(row['p_value'])} | "
            f"{row['median_speedup']:.2f}x | {row['wins_losses']} |"
        )
    lines.append("")

    # 10M Snapshot Table
    sub_10m = df[df["N"] == 10_000_000].copy()
    if not sub_10m.empty:
        lines.append("## Performance at N = 10,000,000\n")
        lines.append(
            "| Key Type | Distribution | Algorithm | Median (ms) | IQR (ms) | ns/elem | Peak Aux Memory (MB) |"
        )
        lines.append("|---|---|---|---:|---:|---:|---:|")
        for kt in ["uint32_t", "uint64_t"]:
            for dist in DIST_ORDER:
                for algo in ALGO_ORDER:
                    match = sub_10m[
                        (sub_10m["key_type"] == kt)
                        & (sub_10m["distribution"] == dist)
                        & (sub_10m["algorithm"] == algo)
                    ]
                    if match.empty:
                        continue
                    r = match.iloc[0]
                    aux_mb = r["peak_aux_bytes"] / (1024.0 * 1024.0)
                    lines.append(
                        f"| `{kt}` | {dist} | {ALGO_LABELS[algo]} | "
                        f"{r['median_ms']:.2f} | {r['iqr_ms']:.2f} | "
                        f"{r['ns_per_elem']:.2f} | {aux_mb:.2f} |"
                    )
        lines.append("")

    # Peak auxiliary memory summary across all N
    lines.append("## Peak Auxiliary Heap Memory by Size\n")
    mem_piv = (
        df.groupby(["key_type", "N", "algorithm"])["peak_aux_bytes"]
        .max()
        .unstack("algorithm")
    )
    cols = [a for a in ALGO_ORDER if a in mem_piv.columns]
    header = "| Key Type | N | " + " | ".join(ALGO_LABELS[c] for c in cols) + " |"
    sep = "|---|---:|" + "|".join("---:" for _ in cols) + "|"
    lines.append(header)
    lines.append(sep)
    for (kt, n_val), row in mem_piv.iterrows():
        vals = " | ".join(f"{int(row[c]):,} B" for c in cols)
        lines.append(f"| `{kt}` | {int(n_val):,} | {vals} |")
    lines.append("")

    if tuning_df is not None and not tuning_df.empty:
        lines.append("## Insertion Sort Cutoff Tuning (`quicksort_baseline`)\n")
        agg = (
            tuning_df.groupby(["key_type", "threshold"])["ns_per_elem"]
            .mean()
            .reset_index()
        )
        lines.append("| Key Type | Threshold | Mean ns/elem |")
        lines.append("|---|---:|---:|")
        for _, row in agg.iterrows():
            lines.append(
                f"| `{row['key_type']}` | {int(row['threshold'])} | {row['ns_per_elem']:.2f} |"
            )
        lines.append("")

    out_path.write_text("\n".join(lines), encoding="utf-8")


def main() -> int:
    results_csv = Path("results/benchmark_results.csv")
    if not results_csv.exists():
        print(f"Error: {results_csv} not found. Run the benchmark executable first.", file=sys.stderr)
        return 1

    df = pd.read_csv(results_csv)
    tuning_csv = Path("results/tuning_results.csv")
    tuning_df = pd.read_csv(tuning_csv) if tuning_csv.exists() else None

    os.makedirs("plots", exist_ok=True)
    os.makedirs("results", exist_ok=True)

    configure_matplotlib()

    wilcoxon_df = compute_wilcoxon_table(df)
    print("\n=== Wilcoxon Signed-Rank Test Results (vs std::sort) ===")
    if not wilcoxon_df.empty:
        print(wilcoxon_df.to_string(index=False))
    else:
        print("No paired observations available for Wilcoxon test.")

    plot_scaling(df, "uint32_t", Path("plots/scaling_32bit.png"))
    plot_scaling(df, "uint64_t", Path("plots/scaling_64bit.png"))
    plot_distributions_10m(df, Path("plots/distributions_10M.png"))

    summary_path = Path("results/summary_table.md")
    write_summary_markdown(df, wilcoxon_df, tuning_df, summary_path)

    print("\nGenerated outputs:")
    print("  - plots/scaling_32bit.png")
    print("  - plots/scaling_64bit.png")
    print("  - plots/distributions_10M.png")
    print("  - results/summary_table.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
