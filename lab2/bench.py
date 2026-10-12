import csv
import os
import subprocess
from statistics import median

cores = os.cpu_count()
if not cores or cores < 5 or cores >= 1024:
    raise SystemExit("Для этого числа ядер подберите набор потоков вручную")
counts = sorted({1, 2, 3 if cores <= 4 else 4, min(8, cores-1), cores,
                 max(32, cores*3), max(128, cores*8), 1024})
if cores == 5:
    counts.insert(2, 3)
if len(counts) != 8 or counts[-1] > 1024:
    raise SystemExit("Уточните набор потоков для этой машины")
rows = []
for cols in (128, 1024):
    data = b"1 -2 0.5 4 " * (1024*cols//4) + b"0 0.125 0 0.125 0.5 0.125 0 0.125 0\n"
    times = {}
    for p in counts:
        samples = []
        for _ in range(3):
            out = subprocess.check_output(
                ["./lab2", "-t", str(p), "1024", str(cols), "3", "5", "-b"],
                input=data, timeout=60)
            samples.append(tuple(float(line.split()[1]) for line in out.splitlines()))
        times[p] = samples
    seq = median(s for samples in times.values() for s, _ in samples)
    for p, samples in times.items():
        par = median(t for _, t in samples)
        row = [1024, cols, cores, p, round(seq, 6), par, round(seq/par, 5), round(seq/par/p, 6)]
        rows.append(row)
        print(*row)
with open("results.csv", "w", newline="") as file:
    writer = csv.writer(file)
    writer.writerow(["rows", "cols", "cores", "threads", "sequential_ms",
                     "parallel_ms", "speedup", "efficiency"])
    writer.writerows(rows)
