"""Prints the comparison of the methods for SPK 0001 from results/distance_*.md, the outputs of
`python3 compare.py DISTANCE --partners 1 --crossings 2`:

    python3 charts.py          Mermaid line charts over the Distance: baseline, dot and the best three
    python3 charts.py table    a table of all methods at Distance 3, the best weighted sum first
"""
import pathlib
import sys

HERE = pathlib.Path(__file__).parent
DATA = []
for d in range(5):
    rows = {}
    for line in (HERE / f"results/distance_{d}.md").read_text().splitlines()[3:]:
        c = [x.strip() for x in line.strip("|\n ").split("|")]
        rows[c[0]] = c
    DATA.append(rows)
# Never two lines of the same color; by-id and dot are references, the others candidates.
LINES = [("by-id", "#888888"), ("dot", "#f2a600"), ("layered+swap-weighted", "#257de0"),
         ("relaxed+swap-partners", "#d62728"), ("relaxed+swap-weighted", "#008a17")]
MEASURES = [("Length of the family lines", "Columns", 1), ("Crossings", "Per picture", 2),
            ("Partners apart", "Pairs per picture", 5), ("Weighted sum", "Columns", 11),
            ("Mean computing time", "Milliseconds", 8)]


def chart(title, axis, column, lines):
    values = [[float(r[n][column]) for r in DATA] for n, _ in lines]
    top = max(max(v) for v in values) * 1.05
    step = next(s for s in (0.5, 1, 2, 5, 10, 20, 50, 100) if top / s <= 12)
    top = (int(top / step) + 1) * step
    print("```mermaid\n---\nconfig:\n  themeVariables:\n    xyChart:\n      plotColorPalette: \""
          + ", ".join(c for _, c in lines) + "\"\n  xyChart:\n    width: 800\n    height: 400\n---\nxychart")
    print(f'    title "{title}"\n    x-axis "Distance" [0, 1, 2, 3, 4]\n    y-axis "{axis}" 0 --> {top:g}')
    for (name, _), v in zip(lines, values):
        print(f'    line "{name}" [{", ".join(f"{x:g}" for x in v)}]')
    print("```\n")


if "table" in sys.argv:
    print("| Method | Length | Crossings | Partners apart | Weighted sum | Mean ms |")
    print("| ---: | ---: | ---: | ---: | ---: | ---: |")
    for c in sorted(DATA[3].values(), key=lambda c: float(c[11])):
        print(f"| {c[0]} | {c[1]} | {c[2]} | {c[5]} | {float(c[11]):.1f} | {c[8]} |")
else:
    for title, axis, column in MEASURES:
        print(f"#### {title}")
        chart(title, axis, column, LINES)
        if column != 8:
            chart(f"{title}, closer, without by-id", axis, column, LINES[1:])
