"""Trajectories of ILS and LNS (one run, seed 1).

Usage: python3 scripts/plot_trajectory.py results_dir
Reads results_dir/trajectories/<instance>_<method>.csv and writes to results_dir/plots/:
  <instance>_trajectory_current.png  objective of the current solution vs time, all methods
  <instance>_trajectory_points.png   every iteration of ILS and of the best LNS version:
                                     solution before LS, after LS, and the current solution
"""

import csv
import sys
from pathlib import Path

import matplotlib.pyplot as plt

ILS = "ils_db1_ns8"
LNS_BEST = "lns_ls_multi_subpaths"
LABELS = {
    ILS: "ILS (db=1, ns=8)",
    "lns_ls_random_nodes": "LNS + LS, random nodes",
    "lns_ls_single_subpath": "LNS + LS, single subpath",
    "lns_ls_multi_subpaths": "LNS + LS, 3–5 subpaths",
    "lns_nols_random_nodes": "LNS, random nodes",
    "lns_nols_single_subpath": "LNS, single subpath",
    "lns_nols_multi_subpaths": "LNS, 3–5 subpaths",
}
COLORS = {"random_nodes": "tab:blue", "single_subpath": "tab:orange", "multi_subpaths": "tab:green"}


def load(path):
    with open(path) as f:
        rows = list(csv.DictReader(f))
    return {k: [float(r[k]) for r in rows] for k in rows[0]}


def plot_current(instance, trajs, out):
    fig, ax = plt.subplots(figsize=(10, 5.5))
    for method, t in trajs.items():
        if method == ILS:
            ax.step(t["time_ms"], t["current"], where="post", color="black", lw=2.2, label=LABELS[method])
        else:
            kind = method.split("_", 2)[2]
            ls = "-" if method.startswith("lns_ls") else "--"
            ax.step(t["time_ms"], t["current"], where="post", color=COLORS[kind], ls=ls, lw=1.5,
                    label=LABELS[method])
    final = [t["current"][-1] for t in trajs.values()]
    lo = min(final)
    ax.set_ylim(lo - 150, lo + 2500)
    ax.set_xlabel("time [ms]")
    ax.set_ylabel("objective of the current solution")
    ax.set_title(f"{instance} – trajectory of the current solution (seed 1)")
    ax.grid(alpha=0.3)
    ax.legend(fontsize=9, ncol=2)
    fig.tight_layout()
    fig.savefig(out, dpi=150)
    plt.close(fig)


def plot_points(instance, trajs, out):
    fig, axes = plt.subplots(1, 2, figsize=(10, 5.5), sharey=True)
    lo = min(min(trajs[m]["current"]) for m in (ILS, LNS_BEST))
    for ax, method in zip(axes, (ILS, LNS_BEST)):
        t = trajs[method]
        before = "after perturbation" if method == ILS else "after destroy-repair"
        label = f"{before} (before LS)"
        median_before = sorted(t["before_ls"][1:])[len(t["before_ls"]) // 2]
        if median_before > lo + 8000:
            label += f",\nmedian {median_before:.0f}: above the chart"
        ax.scatter(t["time_ms"], t["before_ls"], s=3, color="tab:red", alpha=0.35, label=label)
        ax.scatter(t["time_ms"], t["candidate"], s=3, color="tab:blue", alpha=0.35, label="after LS")
        ax.step(t["time_ms"], t["current"], where="post", color="black", lw=1.8, label="current solution")
        ax.set_title(LABELS[method])
        ax.set_xlabel("time [ms]")
        ax.grid(alpha=0.3)
        ax.legend(fontsize=8, loc="upper right", markerscale=3)
    axes[0].set_ylabel("objective")
    axes[0].set_ylim(lo - 300, lo + 8000)
    fig.suptitle(f"{instance} – every iteration of ILS and LNS (seed 1)")
    fig.tight_layout()
    fig.savefig(out, dpi=150)
    plt.close(fig)


def main():
    res = Path(sys.argv[1])
    (res / "plots").mkdir(exist_ok=True)
    files = sorted((res / "trajectories").glob("*.csv"))
    for instance in sorted({f.stem.split("_", 1)[0] for f in files}):
        trajs = {f.stem.split("_", 1)[1]: load(f) for f in files if f.stem.startswith(instance + "_")}
        trajs = {m: trajs[m] for m in LABELS if m in trajs}
        plot_current(instance, trajs, res / "plots" / f"{instance}_trajectory_current.png")
        plot_points(instance, trajs, res / "plots" / f"{instance}_trajectory_points.png")
        print(instance, "trajectory plots written")


if __name__ == "__main__":
    main()
