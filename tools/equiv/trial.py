"""Sonic Rush Adventure equivalence check: try the places the map isn't sure of.

The map puts the functions of a file in the order of its source, which the linked file doesn't always
follow, and learn.py leaves variables with more than one place that fits. Here each doubt is settled by
the check itself: a function that differs is run against the other functions of its file that nothing
matches, and a variable is tried in each of its places. A place is kept only if it is the only one that
makes a function come out the same that didn't.

usage: py tools/equiv/trial.py [rounds]      reads and rewrites build/equiv/symbols.json

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import itertools
import json
import sys
from concurrent.futures import ThreadPoolExecutor

import check
import compile as build
import dwarf
import symbols

TOGETHER, COMBINATIONS = 12, 200  # places of each variable, and combinations, when several have none
PLACES = 40  # places one function is tried in at most
# How much longer one compiler's code can be than the other's, in instructions, for a place to be worth a try.
RATIO, SLACK = 2, 6


def job(project, module, source, f, address, places=()):
    """(the check's job for `f` at `address`, its Blob)."""
    code = project.table.code[module]
    end, _, instructions = code.walk(address & ~1, address & 1)
    blob = check.Blob(project, module, source, f, places=places)
    kind, parameters, _, _ = project.prototypes.get(f.name, (dwarf.UNKNOWN, [], False, False))
    return check.job_bytes(project, f.name, module, address, end, instructions, blob, kind, parameters), blob


def run(project, tasks):
    """The status of each (module, source, f, address, places)."""
    with ThreadPoolExecutor(build.WORKERS) as pool:
        jobs = list(pool.map(lambda t: job(project, *t)[0], tasks))
    return [line[1] for line in check.run_engine(project, jobs, "trial", mode=["quick"])] if jobs else []


def gaps(project, module, addresses):
    """Function starts between the first and the last of `addresses` that aren't one of them."""
    code, result, at = project.table.code[module], [], min(addresses) & ~1
    known = {a & ~1: a for a in addresses}
    while at < max(known):
        address = known.get(at, at)
        end = code.walk(at, address & 1)[0]
        if at not in known:
            result.append(at)
        at = max(end, at + 2) + 3 & ~3
    return result


def main():
    saved = json.load(open(symbols.OUTPUT, encoding="utf-8"))
    project = check.prepare()
    table, beside = project.table, check.nonmatching()
    everything = [(m, s, f) for m, s in project.targets for f in project.objects[s].functions() if (s, f.name) not in beside]

    def key(source, f):
        return table.key(project.target_of[source], f.name, f.bind == 0)

    def place(home, name, address, origin):
        table.found[home][name] = address
        saved["origin"]["%s:%s" % (home, name)] = origin

    rounds = int(sys.argv[1]) if len(sys.argv) > 1 else 4
    for turn in range(rounds):
        placed = [(m, s, f, table.found[m][key(s, f)]) for m, s, f in everything if key(s, f) in table.found[m]]
        status = run(project, [(m, s, f, a, ()) for m, s, f, a in placed])
        good = {(m, s, f.name) for (m, s, f, a), r in zip(placed, status) if r in ("same", "same but order")}
        print("round %d: %d of %d functions the same" % (turn + 1, len(good), len(everything)), flush=True)

        # The functions of each file that don't come out the same, in every place of the file nothing matches.
        files = collections.defaultdict(list)
        for m, s, f, a in placed:
            files[m, s].append((f, a))
        tasks = []
        for (m, s), members in files.items():
            bad = [f for mm, ss, f in everything if (mm, ss) == (m, s) and (m, s, f.name) not in good]
            if not bad:
                continue
            taken = {a for f, a in members if (m, s, f.name) in good}
            free = [a for f, a in members if (m, s, f.name) not in good] + gaps(project, m, [a for _, a in members])
            free = sorted({a for a in free if a not in taken and table.code[m].walk(a & ~1, a & 1)[2]})[:PLACES]
            length = {a: len(table.code[m].walk(a & ~1, a & 1)[2]) for a in free}
            tasks += [(m, s, f, a, ()) for f in bad for a in free if table.found[m].get(key(s, f)) != a
                      and f.size // 4 <= RATIO * length[a] + SLACK and length[a] <= RATIO * f.size // 4 + SLACK]
        print("  %d tries of functions" % len(tasks), flush=True)
        fits, claims = collections.defaultdict(list), collections.Counter()
        for (m, s, f, a, _), r in zip(tasks, run(project, tasks)):
            if r == "same":
                fits[m, s, f.name].append((f, a))
                claims[m, a] += 1
        moved = 0
        for (m, s, _), places in fits.items():
            if len(places) == 1 and claims[m, places[0][1]] == 1:
                f, a = places[0]
                place(m, key(s, f), a, "trial")
                moved += 1

        # The variables of what still differs, in each of their places.
        tasks, meaning, together = [], [], []
        for m, s, f, a in placed:
            if (m, s, f.name) in good or (m, s, f.name) in fits:
                continue
            _, blob = job(project, m, s, f, a)
            lost = [n for n in blob.used if n and table.get(m, n) is None and "%s:%s" % (m, n) in saved["candidates"]]
            if 1 < len(lost) <= 4:  # none of them alone makes it the same
                sets = [saved["candidates"]["%s:%s" % (m, n)][:TOGETHER] for n in lost]
                choices = [c for c in itertools.product(*sets) if len(set(c)) == len(c)]
                together += [(m, s, f, a, dict(zip(lost, c))) for c in choices[:COMBINATIONS]]
            for name in blob.used:
                for address in saved["candidates"].get("%s:%s" % (m, name), ()):
                    if table.get(m, name) != address:
                        tasks.append((m, s, f, a, {name: address}))
                        meaning.append((m, name, address))
        print("  %d tries of variables" % (len(tasks) + len(together)), flush=True)
        gains = collections.defaultdict(collections.Counter)
        for (m, name, address), r in zip(meaning, run(project, tasks)):
            if r == "same":
                gains[m, name][address] += 1
        settled = 0
        fitting = collections.defaultdict(list)
        for (m, s, f, a, places), r in zip(together, run(project, together)):
            if r == "same":
                fitting[m, s, f.name].append(places)
        for (m, s, _), found in fitting.items():
            if len(found) == 1:
                for name, address in found[0].items():
                    if table.get(m, name) is None:
                        place(table.module_at(address, m) or m, name, address, "trial")
                        settled += 1
        for (m, name), counter in gains.items():
            (address, count), *others = counter.most_common(2)
            if not others or others[0][1] < count:
                for home in {m, "arm9"}:
                    if table.found[home].get(name) is not None:
                        del table.found[home][name]
                place(table.module_at(address, m) or m, name, address, "trial")
                settled += 1
        print("  %d functions moved, %d variables settled" % (moved, settled), flush=True)
        saved["modules"] = table.found
        with open(symbols.OUTPUT, "w", encoding="utf-8", newline="\n") as out:
            json.dump(saved, out, indent=0)
        if not moved and not settled:
            break


if __name__ == "__main__":
    main()
