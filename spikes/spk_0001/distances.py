"""Means over out/distances/METHOD_FAMILY.txt, the output of Spike0001 ... --distances, for families 1 to 10."""
import collections
import glob
import pathlib

HERE = pathlib.Path(__file__).parent
for method in ("partners", "weighted"):
    files = sorted(glob.glob(str(HERE / f"out/distances/{method}_*.txt")))
    total = collections.defaultdict(lambda: [0] * 11)
    for f in files:
        for line in open(f):
            c = [x.strip() for x in line.strip("| \n").split("|")]
            steps = int(c[3])
            # The Distances that only a few pictures reach are taken together.
            o = total[c[0], c[1], min(int(c[2]), 7)]
            o[0] += steps
            for i, x in enumerate(map(float, c[4:]), 1):
                o[i] = max(o[i], x) if i in (3, 9) else o[i] + x * steps
    print(f"relaxed+swap-{method}, {len(files)} families; Distance 7 is 7 and more")
    print("| Next Picture | Direction | Distance | Steps | Persons | Changed % | Worst % | Shift of the Near Persons, Columns | Crossings | Partners Apart | Length | ms | Slowest ms | Differs from the Way up % |")
    print("|" + " ---: |" * 14)
    for k, o in total.items():
        print(f"| {k[0]} | {k[1]} | {k[2]} | {o[0]} | "
              + " | ".join(f"{x:.0f}" if i in (3, 9) else f"{x / o[0]:.2f}" for i, x in enumerate(o[1:], 1)) + " |")
