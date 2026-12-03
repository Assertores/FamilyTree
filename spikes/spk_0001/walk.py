"""Means over out/FOLDER/DISTANCE_FAMILY.txt, the output of Spike0001 ... --walk, for families 1 to 10:

    python3 walk.py [FOLDER]   walk with swap-weighted, or walk_partners with swap-partners
"""
import glob
import pathlib
import sys

HERE = pathlib.Path(__file__).parent
FOLDER = sys.argv[1] if len(sys.argv) > 1 else "walk"
for d in (1, 2, 3):
    total = {}
    files = sorted(glob.glob(str(HERE / f"out/{FOLDER}/{d}_*.txt")))
    for f in files:
        for line in open(f):
            c = [x.strip() for x in line.strip("| \n").split("|")]
            o = total.setdefault(c[0], [0] * 9)
            for i, x in enumerate(map(float, c[1:])):
                o[i] = max(o[i], x) if i in (1, 8) else o[i] + x
    print(f"Distance {d}, {len(files)} families")
    print("| Next Picture | Changed % | Worst % | Crossings | Partners Apart | Length | Weighted Sum | Weighted Sum, Last 5 Steps | ms | Slowest ms |")
    print("|" + " ---: |" * 10)
    for k, v in total.items():
        print(f"| {k} | " + " | ".join(f"{x if i in (1, 8) else x / len(files):.2f}" for i, x in enumerate(v)) + " |")
