"""Writes a made-up family as a Data Folder: python3 make_family.py [PERSONS] [SEED] [FOLDER] [no-four].

It holds what a real family may hold: remarriages, Partners from different branches of the family,
Partners of different generations, so that Children are several rows below their Parents, a Child
with four Parents, unless no-four is given, and no conflicting Generations.
"""
import json
import pathlib
import random
import shutil
import sys

COUNT = int(sys.argv[1]) if len(sys.argv) > 1 else 150
SEED = int(sys.argv[2]) if len(sys.argv) > 2 else 1
OUT = pathlib.Path(sys.argv[3] if len(sys.argv) > 3
                   else pathlib.Path(__file__).parent / f"out/family_{COUNT}_{SEED}")
R = random.Random(SEED)

FIRST = ("Anna Bert Clara David Emma Finn Greta Hans Ida Jakob Klara Ludwig Maria Nils Olga Paul Rosa "
         "Simon Thea Udo Vera Willi Xenia Yannick Zita Alma Bruno Dora Emil Frieda Georg Hedwig Ivo "
         "Julia Karl Lena Moritz Nora Otto Paula").split()
LAST = ("Huber Weber Schmidt Roth Maier Braun Vogel Keller Wolf Lang Kraus Beck Fuchs Horn Sommer "
        "Winter Berg Stein Linde Adler").split()

last_of = {}
parents = {}   # Child -> set of Parents
next_id = 0


def person(last=None):
    global next_id
    next_id += 1
    last_of[next_id] = last or R.choice(LAST)
    return next_id


def generations():
    """The Generations as REQ 0045 assigns them, or None if they conflict."""
    g = dict.fromkeys(last_of, 0)
    for _ in range(len(last_of) + 2):
        changed = False
        for child, ps in parents.items():
            level = max(g[p] for p in ps)
            for p in ps:
                if g[p] < level:
                    g[p] = level
                    changed = True
            if g[child] < level + 1:
                g[child] = level + 1
                changed = True
        if not changed:
            return g
    return None


def family(a, b, count):
    """Children of a and b, unless the Generations conflict then."""
    children = [person(last_of[a]) for _ in range(count)]
    for c in children:
        parents[c] = {a, b}
    if generations() is None:
        global next_id
        for c in children:
            del parents[c], last_of[c]
        next_id -= count
        return []
    return children


def ancestors(p):
    found, stack = set(), [p]
    while stack:
        for q in parents.get(stack.pop(), ()):
            if q not in found:
                found.add(q)
                stack.append(q)
    return found


CHILDREN = [1, 1, 2, 2, 2, 3, 3, 4, 5]
current = []
for _ in range(3):
    current += family(person(), person(), R.choice([2, 3, 4]))
waiting = list(current)          # without a Partner yet
while next_id < COUNT and waiting:
    a = waiting.pop(0)
    if R.random() < 0.15:
        continue                 # no Children
    b = None
    others = [p for p in waiting if not (ancestors(p) & ancestors(a)) and p not in ancestors(a)]
    if others and R.random() < 0.25:
        # From another branch: mostly of about the same age, sometimes far apart.
        b = R.choice(others if R.random() < 0.3 else others[:6])
    if b is not None:
        waiting.remove(b)
    else:
        b = person()
    children = family(a, b, R.choice(CHILDREN))
    waiting += children
    for _ in range(2):
        if R.random() < 0.15:    # again with another Partner
            waiting += family(R.choice([a, b]), person(), R.choice([1, 1, 2]))

# One Child with two birth Parents and two adoptive Parents.
couples = sorted({tuple(sorted(ps)) for ps in parents.values()})
R.shuffle(couples)
for x in couples if "no-four" not in sys.argv else []:
    done = False
    for child, ps in sorted(parents.items()):
        if len(ps) == 2 and not ps & set(x) and child not in x and child not in ancestors(x[0]) | ancestors(x[1]):
            old = set(ps)
            parents[child] = old | set(x)
            if generations() is not None:
                done = True
                break
            parents[child] = old
    if done:
        break

shutil.rmtree(OUT, ignore_errors=True)
OUT.mkdir(parents=True)
for p, last in last_of.items():
    folder = OUT / f"{p}_{last}"
    folder.mkdir()
    (folder / "data.json").write_text(json.dumps({
        "Version": "1F10B769-08DE-442F-85BA-737B7F2B4803", "Id": p,
        "FirstNames": [R.choice(FIRST)], "LastNames": [last]}, ensure_ascii=False))
rows = ["Version,227E82BA-6603-426C-9C95-5BC86A10A642", "personA,personB,type,relationship,start,end"]
rows += [f"{q},{child},StrictlyLower,Kind,," for child, ps in parents.items() for q in sorted(ps)]
(OUT / "relations.csv").write_text("\n".join(rows) + "\n")

g = generations()
families = {frozenset(ps) for ps in parents.values()}
partners = {}
for ps in families:
    for q in ps:
        partners.setdefault(q, set()).update(ps - {q})
gaps = [g[c] - max(g[q] for q in ps) for c, ps in parents.items()]
print(f"{OUT}: {len(last_of)} Persons, {len(families)} sets of Parents, {max(g.values()) + 1} rows, "
      f"{sum(len(x) > 1 for x in partners.values())} Persons with several Partners, "
      f"{sum(len(x) > 2 for x in partners.values())} with three or more, "
      f"{sum(x > 1 for x in gaps)} Children more than one row below (at most {max(gaps)}), "
      f"{sum(len(ps) > 2 for ps in families)} set of four Parents")
