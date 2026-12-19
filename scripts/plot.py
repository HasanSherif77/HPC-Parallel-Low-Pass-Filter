# Draws the charts for the report from results.csv and prints a speedup table.
# Run from the LowPassFilter folder:  python scripts/plot.py
# Speedup = sequential time / parallel time
import csv
import os
import matplotlib.pyplot as plt

# read the results; times[(version, image, k, workers)] = list of times
times = {}
for row in csv.DictReader(open("results.csv")):
    key = (row["version"], row["image"], int(row["k"]), int(row["workers"]))
    times.setdefault(key, []).append(float(row["time_ms"]))

# best (minimum) time of the repeated runs: removes slow runs caused by other programs
# or by Windows putting a thread on a slower E-core of the CPU
avg = {key: min(t) for key, t in times.items()}

images = list(dict.fromkeys(key[1] for key in avg))
kernels = sorted(set(key[2] for key in avg))
workers = sorted(set(key[3] for key in avg if key[0] != "sequential"))
os.makedirs("Data/Output/charts", exist_ok=True)


def seq_time(img, k):
    return avg[("sequential", img, k, 1)]


# chart 1: time vs number of threads/processes (one figure per kernel size)
for k in kernels:
    rows = (len(images) + 1) // 2  # 2 charts per row
    fig, axes = plt.subplots(rows, 2, figsize=(10, 4 * rows), squeeze=False)
    for ax, img in zip(axes.flat, images):
        ax.plot(workers, [avg[("openmp", img, k, n)] for n in workers], "o-", label="OpenMP")
        ax.plot(workers, [avg[("mpi", img, k, n)] for n in workers], "o-", label="MPI")
        ax.axhline(seq_time(img, k), color="gray", linestyle="--", label="Sequential")
        ax.set_title(f"{img}, kernel {k}x{k}")
        ax.set_xlabel("threads / processes")
        ax.set_ylabel("time (ms)")
        ax.set_xticks(workers)
        ax.grid(alpha=0.3)
        ax.legend()
    fig.tight_layout()
    fig.savefig(f"Data/Output/charts/time_k{k}.png", dpi=150)
    plt.close(fig)

# chart 2: speedup with the biggest kernel
k = kernels[-1]
fig, axes = plt.subplots(1, 2, figsize=(11, 4))
for ax, version, name in [(axes[0], "openmp", "OpenMP"), (axes[1], "mpi", "MPI")]:
    for img in images:
        ax.plot(workers, [seq_time(img, k) / avg[(version, img, k, n)] for n in workers], "o-", label=img)
    ax.plot(workers, workers, ":", color="gray", label="ideal")
    ax.set_title(f"{name} speedup, kernel {k}x{k}")
    ax.set_xlabel("threads / processes")
    ax.set_ylabel("speedup")
    ax.set_xticks(workers)
    ax.grid(alpha=0.3)
    ax.legend()
fig.tight_layout()
fig.savefig(f"Data/Output/charts/speedup_k{k}.png", dpi=150)
plt.close(fig)

# table: best time of each version (number of threads/processes in brackets)
print("| image | kernel | sequential (ms) | best OpenMP (ms) | speedup | best MPI (ms) | speedup |")
print("|---|---|---|---|---|---|---|")
for img in images:
    for k in kernels:
        s = seq_time(img, k)
        row = f"| {img} | {k}x{k} | {s:.1f} |"
        for version in ["openmp", "mpi"]:
            best_n = min(workers, key=lambda n: avg[(version, img, k, n)])
            best = avg[(version, img, k, best_n)]
            row += f" {best:.1f} ({best_n}) | {s / best:.2f}x |"
        print(row)
print("\nCharts saved in Data/Output/charts")
