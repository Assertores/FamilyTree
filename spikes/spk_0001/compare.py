"""Compares the orders over the made-up families 1 to 20 and prints a Markdown table of the means.

    python3 compare.py            each family as a whole
    python3 compare.py DISTANCE   the Family Trees of every third Person
    python3 compare.py DISTANCE no-four ...   the families without a Child with four Parents
    python3 compare.py DISTANCE ... --only NAME,NAME --partners N --crossings N --shared   as in main.cpp
"""
import collections
import concurrent.futures
import os
import pathlib
import re
import subprocess
import sys

HERE = pathlib.Path(__file__).parent
ENV = dict(os.environ, QT_QPA_PLATFORM="offscreen")
DISTANCE = sys.argv[1] if len(sys.argv) > 1 else "data"
FOUR = "no-four" not in sys.argv
OPTIONS = [a for a in sys.argv[2:] if a != "no-four"]


def measure(job):
    seed, person = job
    out = subprocess.run([HERE / "build/Spike0001", HERE / ("out/family_150_" + ("" if FOUR else "nofour_") + str(seed)), "--person", str(person),
                          "--distance", DISTANCE, "--measure", *OPTIONS], env=ENV, capture_output=True, text=True, check=True).stdout
    rows = {}
    for line in out.splitlines()[2:]:
        cells = [c.strip() for c in line.strip("| \n").split("|")]
        apart = int(re.match(r"(\d+) of", cells[4]).group(1))
        rows[cells[0]] = [float(cells[1]), int(cells[2]), int(cells[3]), apart, float(cells[5]), float(cells[6]), float(cells[9]), -int(cells[10]), float(cells[12]), int(cells[13])]
    return rows


jobs = [(s, 1) for s in range(1, 21)] if DISTANCE == "data" else [(s, p) for s in range(1, 21) for p in range(1, 151, 3)]
with concurrent.futures.ThreadPoolExecutor(8) as pool:
    results = list(pool.map(measure, jobs))
total = collections.defaultdict(lambda: [0.0] * 10)
best = collections.Counter()
slowest = collections.Counter()
for rows in results:
    for name, values in rows.items():
        total[name] = [a + b for a, b in zip(total[name], values)]
        slowest[name] = max(slowest[name], values[6])
    fewest = min(v[1] for v in rows.values())
    best.update(n for n, v in rows.items() if v[1] == fewest)
n = len(results)
print(f"{n} pictures")
print("| Order | Length | Crossings | Fewest Crossings | Overlaps | Partners Apart | Width | Height | ms | Slowest ms | Crossings the Best Order of Family Lines Would Save | Weighted Sum | Lines Moved Apart |")
print("|" + " ---: |" * 13)
for name, v in total.items():
    print(f"| {name} | {v[0]/n:.1f} | {v[1]/n:.2f} | {best[name]} | {v[2]/n:.2f} | {v[3]/n:.2f} | {v[4]/n:.0f} | {v[5]/n:.0f} | {v[6]/n:.1f} | {slowest[name]:.0f} | {v[7]/n:.3f} | {v[8]/n:.2f} | {v[9]/n:.2f} |")
