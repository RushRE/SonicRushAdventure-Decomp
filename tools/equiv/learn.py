"""Sonic Rush Adventure equivalence check: where the C's variables are in the ROM.

The assembly names few of the variables of the files that are C already, and mwcc reaches the
variables of a file from one of them, so the literals of the original don't tell them apart. What does
is the use: both sides run the same cases, and the place where the original reads and writes what the C
reads and writes in a variable, in every function that has it, is that variable's.

usage: py tools/equiv/learn.py [-v] [--again]      reads and rewrites build/equiv/symbols.json

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import json
import sys
from concurrent.futures import ThreadPoolExecutor

import check
import compile as build
import dwarf
import symbols

SMALL = 40     # bytes of a function that could come out the same as another one's by chance
ENOUGH = 0.8   # of the uses of a variable that have to be at the place chosen, on average over its functions
CANDIDATES = 12  # places kept for trial.py
MARGIN = 1.15  # how much better than the next place it has to be


def doubtful_names(project):
    """The names whose address is a guess that no function that comes out the same confirms.

    The first time there is nothing to confirm them with, and only elimination's are taken for guesses; with
    --again, the last check's results tell, and the functions placed by their order in the source are in too.
    """
    table = project.table
    if "--again" not in sys.argv:
        return {key.split(":", 1)[1] for key, origin in table.origin_text.items() if origin.startswith(("elimination", "use"))}
    rows = [line.rstrip("\n").split("\t") for line in open(check.RESULTS, encoding="utf-8")]
    good = {(r[1], r[3], r[2]) for r in rows if r[4] in ("same", "same but order")}
    confirmed = set()

    def names(item):
        module, source, f = item
        if (module, source, f.name) not in good:
            return set()
        own = {table.key(project.target_of[source], f.name, f.bind == 0)} if f.size > SMALL else set()
        return check.Blob(project, module, source, f).used | own

    with ThreadPoolExecutor(build.WORKERS) as pool:
        for used in pool.map(names, [(m, s, f) for m, s in project.targets for f in project.objects[s].functions()]):
            confirmed |= used
    return {name for name in (key.split(":", 1)[1] for key, origin in table.origin_text.items()
                              if origin.startswith(("elimination", "use", "order", "trial"))) if name not in confirmed}


def note(project, doubtful):
    """Run every matching function that uses a doubtful variable: [(module, Blob, its uses of variables)]."""
    beside = check.nonmatching()

    def one(item):
        module, source, f = item
        table = project.table
        key = table.key(project.target_of[source], f.name, f.bind == 0)
        address = table.found[module].get(key)
        if address is None or (source, f.name) in beside or (key in doubtful and f.size <= SMALL):
            return None
        blob = check.Blob(project, module, source, f, doubtful)
        if not blob.private and not blob.unknown:
            return None
        end, _, code = table.code[module].walk(address & ~1, address & 1)
        kind, parameters, _, _ = project.prototypes.get(f.name, (dwarf.UNKNOWN, [], False, False))
        return module, blob, check.job_bytes(project, f.name, module, address, end, code, blob, kind, parameters), f.name

    wanted = [(m, s, f) for m, s in project.targets for f in project.objects[s].functions()]
    with ThreadPoolExecutor(build.WORKERS) as pool:
        found = [r for r in pool.map(one, wanted) if r]
    lines = check.run_engine(project, [r[2] for r in found], "accesses", mode=["accesses"])
    return [(m, blob, line[5], name) for (m, blob, _, name), line in zip(found, lines)]


def uses(text, side):
    """One side's uses: {(case, kind and size): {address: {values}}}."""
    result = collections.defaultdict(lambda: collections.defaultdict(set))
    for item in text.split(";"):
        if item.startswith(side):
            _, case, kind, address, value = item.split(" ")
            result[int(case), kind if kind[0] != "a" else kind + value][int(address, 16)].add(value)
    return result


def vote(module, blob, text, taken):
    """What one function says of its private variables: [(name, {place: share of the uses found there})]."""
    ours, theirs = uses(text, "c"), uses(text, "o")
    ranges = []
    for name, at in blob.private.items():
        size = max([s.size for s in blob.e.symbols if blob.placed.get(s.section) is not None and blob.placed[s.section] + s.value == at and s.size] or [4])
        ranges.append((check.BLOB_BASE + at, check.BLOB_BASE + at + size, name))
    # NOWHERE's variables, which the file only declares, stand 16 bytes apart: only their first bytes tell.
    ranges += [(a, a + (16 if blob.is_variable.get(n) else 1), n) for n, a in blob.unknown.items() if a]
    result = []
    for first, last, name in ranges:
        mine = [(key, address - first, value) for key, places in ours.items() for address, values in places.items()
                if first <= address < last for value in values]
        if not mine:
            continue
        counter = collections.Counter()
        for key, offset, value in mine:
            same = key[1][0] == "w"
            if key[1][0] == "f":  # another compiler may make a call more or less before it
                for near, share in ((0, 1.0), (-1, 0.4), (1, 0.4)):
                    for address in theirs.get((key[0], "f%d" % (int(key[1][1:]) + near)), {}):
                        if address not in taken:
                            counter[address] += share
                continue
            for address, values in theirs.get(key, {}).items():
                if address not in taken:
                    counter[address - offset] += 1.0 if not same or value in values else 0.5
        result.append((name, {a: w / len(mine) for a, w in counter.items()}))
    return result


def main():
    project = check.prepare()
    table = project.table
    table.origin_text = json.load(open(symbols.OUTPUT, encoding="utf-8"))["origin"]
    doubtful = doubtful_names(project)
    noted = note(project, doubtful)
    print("%d names to place; %d functions use them" % (len(doubtful), len(noted)))
    sure = {a & ~1 for m, names in table.found.items() for n, a in names.items() if n not in doubtful}
    chosen, open_, candidates = {}, {}, {}
    for turn in range(8):
        taken = sure | set(chosen.values())
        votes, functions = collections.defaultdict(collections.Counter), collections.Counter()
        with ThreadPoolExecutor(build.WORKERS) as pool:
            for (module, blob, text, name), result in zip(noted, pool.map(lambda n: vote(n[0], n[1], n[2], taken), noted)):
                for variable, places in result:
                    if (module, variable) in chosen:
                        continue
                    functions[module, variable] += 1
                    votes[module, variable].update(places)
        new, wanted = {}, collections.Counter()
        for key, counter in votes.items():
            (place, weight), *others = counter.most_common(2) or [(0, 0)]
            candidates.setdefault("%s:%s" % key, [a for a, w in counter.most_common(CANDIDATES) if w >= weight * 0.6])
            if weight >= ENOUGH * functions[key] and (not others or weight >= MARGIN * others[0][1]):
                new[key] = place
                wanted[place] += 1
            else:
                open_[key] = [(hex(a), round(w, 2)) for a, w in counter.most_common(4)], functions[key]
        new = {k: p for k, p in new.items() if wanted[p] == 1}
        print("round %d: %d placed, %d left" % (turn + 1, len(new), len(votes) - len(new)))
        if not new:
            break
        chosen.update(new)
    saved = json.load(open(symbols.OUTPUT, encoding="utf-8"))
    moved = same = 0
    for (module, name), place in chosen.items():
        home = table.module_at(place, module) or module
        old = table.get(module, name)
        moved, same = moved + (old is not None and old != place), same + (old == place)
        for m in {module, "arm9"}:
            if name in doubtful:
                saved["modules"][m].pop(name, None)
                saved["origin"].pop("%s:%s" % (m, name), None)
        saved["modules"][home][name] = place
        saved["origin"]["%s:%s" % (home, name)] = "use in its functions"
    print("%d placed: %d as elimination had them, %d moved, %d new" % (len(chosen), same, moved, len(chosen) - same - moved))
    if "-v" in sys.argv:
        for key, (places, count) in sorted(open_.items()):
            if key not in chosen:
                print("  ", *key, count, "functions", places)
    saved.setdefault("candidates", {}).update(candidates)
    with open(symbols.OUTPUT, "w", encoding="utf-8", newline="\n") as out:
        json.dump(saved, out, indent=0)


if __name__ == "__main__":
    main()
