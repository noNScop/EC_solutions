#!/usr/bin/env python3
"""Assignment 8: scatter charts of similarity against objective value.

Usage: python3 scripts/plot_correlation.py results/task_8
Writes one PNG per (instance, reference, measure) to <results_dir>/plots.
"""
import csv
import sys
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt

REFERENCES = {
    "average": "average similarity to all other local optima",
    "best": "similarity to the best of 1000 local optima",
    "good": "similarity to a very good solution",
}
MEASURES = {"edges": "common edges", "nodes": "common selected nodes"}


def read_csv(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f))


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    results = Path(sys.argv[1])
    data = read_csv(results / "similarities.csv")
    correlations = read_csv(results / "correlations.csv")
    out_dir = results / "plots"
    out_dir.mkdir(exist_ok=True)

    for c in correlations:
        instance, reference, measure = c["instance"], c["reference"], c["measure"]
        column = f"{reference}_{measure}"
        # An empty value marks the reference solution itself, which is not plotted.
        points = [
            (int(row["objective"]), float(row[column]))
            for row in data
            if row["instance"] == instance and row[column] != ""
        ]
        x, y = zip(*points)

        title = f"{instance}: {REFERENCES[reference]}\n{MEASURES[measure]}, r = {float(c['correlation']):.3f}"
        if c["reference_objective"]:
            title += f", reference objective = {c['reference_objective']}"

        fig, ax = plt.subplots(figsize=(7, 5))
        ax.scatter(x, y, s=10, alpha=0.5, edgecolors="none")
        ax.set_title(title, fontsize=11)
        ax.set_xlabel("Objective function value")
        ylabel = f"Number of {MEASURES[measure]}"
        ax.set_ylabel(f"Average number of {MEASURES[measure]}" if reference == "average" else ylabel)
        ax.grid(alpha=0.3)
        fig.tight_layout()
        fig.savefig(out_dir / f"{instance}_{column}.png", dpi=150)
        plt.close(fig)

    print(f"Saved {len(correlations)} charts to {out_dir}")


if __name__ == "__main__":
    main()
