"""Sonic Rush Adventure equivalence check: the list of what is still to be written in C.

A function is left when it is in asm/, or when its C is empty (NONMATCH_FUNC keeps the assembly beside it), or when
its C is written and doesn't pass the check. Each one goes with its size and with the function of the first game,
Sonic Rush, that it is or looks like, whose C is already written.

    py tools/equiv/left.py [FIRST_GAME_ROM FIRST_GAME_DECOMP]

Reads build/equiv/results.tsv (check.py). Writes build/equiv/left.tsv and prints the totals.
The first game's ROM and its list of symbols are of different regions, so the symbols are laid over the ROM by
their order and sizes (`lay`); the ones that don't fit are left out and counted.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import difflib
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check
import compile as build
import rom
import symbols

OUTPUT = "build/equiv/left.tsv"
# Nintendo's online service (GameSpy's library under it): it isn't ported, and is counted apart.
ONLINE = re.compile(r"vsFriendsListMenu|vsRegisterFriendCodeMenu|vsMenu_thumb_0|leaderboard|networkHandler|netConfig|DWC", re.I)
SAME, ALIKE = 1.0, 0.85     # how alike two functions' instructions are; below ALIKE it says nothing
SHORT = 6                   # instructions under which looking alike says nothing
LONG = 24                   # bytes of a function that can't fit by chance
DRIFT = range(-0x400, 0x404, 2)  # how much a region's function may have moved against the one before


def shape(module_code, address, thumb):
    """The instructions of a function as (exact, loose) tuples, without what depends on where it is.

    `exact` keeps registers and constants and drops the distances of calls and literals; `loose` keeps only the
    operation.
    """
    m = module_code.m
    _, _, code = module_code.walk(address, thumb)
    exact, loose = [], []
    for at in sorted(a & ~1 for a in code):
        if thumb:
            w = m.half(at)
            if w >> 12 in (13, 14, 15):
                w &= 0xFF00 if w >> 12 == 13 else 0xF800
            elif w >> 11 == 9:
                w &= 0xFF00
            exact.append(w)
            loose.append(w >> 9 if w >> 13 != 1 else w >> 11)
        else:
            w = m.word(at)
            if w >> 25 & 7 == 5:
                w &= 0xFF000000
            elif w >> 26 & 3 == 1 and w >> 16 & 15 == 15:
                w &= 0xFFFFF000
            exact.append(w)
            loose.append(w >> 20)
    return tuple(exact), tuple(loose)


def lay(module, listed):
    """{name: (address, thumb)} of a list of symbols of another region laid over `module`; and how many didn't fit."""
    code, found, drift, lost, ends = symbols.Code(module), {}, 0, 0, {}

    def fits(entry, d):
        name, thumb, size, address = entry
        at = address + d
        if not code.inside(at) or at & (1 if thumb else 3):
            return False
        if (at, thumb) not in ends:
            try:
                ends[at, thumb] = code.walk(at, thumb)[0]
            except Exception:
                ends[at, thumb] = 0
        return size - 3 <= ends[at, thumb] - at <= size

    for i, entry in enumerate(listed):
        if not fits(entry, drift):
            # Short functions fit anywhere: the next long ones say whether the code has moved.
            ahead = [e for e in listed[i:i + 60] if e[2] >= LONG][:10]
            if sum(fits(e, drift) for e in ahead) < len(ahead) - 3:
                best = max(DRIFT, key=lambda d: (sum(fits(e, drift + d) for e in ahead), -abs(d)))
                if sum(fits(e, drift + best) for e in ahead) >= max(1, len(ahead) - 3):
                    drift += best
        if fits(entry, drift):
            found[entry[0]] = (entry[3] + drift, entry[1])
        else:
            lost += 1
    return found, lost


def first_game(path, decomp):
    """The first game's functions: [(name, exact, loose)]."""
    modules = {m.name: m for m in rom.load(path)}
    itcm = modules["arm9"].blocks[0]
    folder = os.path.join(decomp, "config/eur/arm9")
    places = [(modules["arm9"], "symbols.txt"), (itcm, "itcm/symbols.txt"),
              (list(modules.values())[1], "overlays/ov000/symbols.txt"), (list(modules.values())[2], "overlays/ov001/symbols.txt")]
    out = []
    for module, name in places:
        listed = []
        for line in open(os.path.join(folder, name), encoding="utf-8"):
            if m := re.match(r"(\S+) kind:function\((arm|thumb),size=(\w+)[^)]*\) addr:(\w+)", line):
                listed.append((m[1], m[2] == "thumb", int(m[3], 16), int(m[4], 16)))
        listed.sort(key=lambda e: e[3])
        if not hasattr(module, "blocks"):
            module.blocks = []
        found, lost = lay(module, listed)
        print("first game, %s: %d functions laid of %d" % (name, len(found), len(listed)), flush=True)
        code = symbols.Code(module)
        out += [(n, *shape(code, a, t)) for n, (a, t) in found.items()]
    return out


def left_functions(project):
    """[(module, address, name, file, why, source)] of what isn't C that passes."""
    out, seen = [], set()
    # One of asm/ may have its C too, where mwcc can't build its assembly inside a C file.
    for line in open(check.RESULTS, encoding="utf-8"):
        address, module, _, _, status, *_ = line.split("\t")
        if status == "same":
            seen.add((module, int(address, 16) & ~1))
    places = collections.defaultdict(list)
    for module, names in project.table.found.items():
        for name, address in names.items():
            places[name.rpartition("|")[2]].append((module, address, name))
    missing = []
    for folder, _, files in os.walk("asm"):
        for file in sorted(files):
            if not file.endswith(".s"):
                continue
            path = os.path.join(folder, file).replace("\\", "/")
            text = open(path, encoding="utf-8").read()
            for m in re.finditer(r"^\s*(?:arm|thumb|non_word_aligned_thumb|local_arm|local_thumb)_func_start\s+(\S+)(?:\s*\n\s*\1:\s*//\s*0x([0-9A-Fa-f]+))?", text, re.M):
                here = places.get(m[1], [])
                if m[2]:
                    here = [p for p in here if p[1] & ~1 == int(m[2], 16)] or here
                if not here:
                    missing.append((path, m[1], m[2]))
                    continue
                module, address, _ = here[0]
                if (module, address & ~1) not in seen:
                    seen.add((module, address & ~1))
                    out.append((module, address, m[1], path, "assembly"))
    # A static whose name the map doesn't have: its address is in the comment or in its own name.
    module_of = {path: module for module, _, _, path, _ in out}
    lost = []
    for path, name, address in missing:
        address = address or (re.search(r"_(2[0-9A-F]{6})$", name) or [None, None])[1]
        if not address or path not in module_of:
            lost.append((path, name))
            continue
        module, address = module_of[path], int(address, 16)
        if (module, address & ~1) not in seen:
            seen.add((module, address & ~1))
            thumb = re.search(r"thumb_func_start\s+%s\s" % re.escape(name), open(path, encoding="utf-8").read()) is not None
            out.append((module, address | thumb, name, path, "assembly"))
    empty = empty_bodies()
    for line in open(check.RESULTS, encoding="utf-8"):
        address, module, name, source, status, _, _, _, beside, _, *_ = line.rstrip("\n").split("\t")
        if not beside:
            continue
        key = module, int(address, 16) & ~1
        why = "no C yet" if (source, name) in empty else "C that passes" if status == "same" else "C that isn't proved: " + status
        if key not in seen and why != "C that passes":
            seen.add(key)
            out.append((module, int(address, 16) | project.table.found[module].get(name, 0) & 1, name, source, why))
    return out, lost


def empty_bodies():
    """{(source, name)} of the NONMATCH_FUNC whose NON_MATCHING part has no C."""
    found = set()
    for source in build.sources():
        for m in re.finditer(r"^NONMATCH_FUNC\s+([^;{]*?)\s*\{(.*?)^\}", build.read(source), re.M | re.S):
            name = re.sub(r"\(.*", "", m[1], flags=re.S).split()[-1].lstrip("*&")
            body = re.search(r"#ifdef\s+NON_MATCHING(.*?)#else", m[2], re.S)
            text = re.sub(r"//[^\n]*|/\*.*?\*/", "", body[1] if body else "", flags=re.S)
            if not text.strip():
                found.add((source, name))
    return found


def main():
    project = check.prepare()
    functions, missing = left_functions(project)
    if missing:
        print("%d functions of asm/ without a place in the map: %s" % (len(missing), missing[:6]))
    first = first_game(sys.argv[1], sys.argv[2]) if len(sys.argv) > 2 else []
    by_exact, by_loose, grams = collections.defaultdict(list), collections.defaultdict(list), collections.defaultdict(set)
    for i, (name, exact, loose) in enumerate(first):
        by_exact[exact].append(name)
        by_loose[loose].append(name)
        for k in range(len(loose) - 3):
            grams[loose[k:k + 4]].add(i)

    def look(f):
        module, address, name, path, why = f
        code = project.table.code[module]
        end = code.walk(address & ~1, address & 1)[0]
        exact, loose = shape(code, address & ~1, address & 1)
        size, twin, kind = end - (address & ~1), "", ""
        if len(exact) >= SHORT and exact in by_exact:
            twin, kind = by_exact[exact][0], "the same code"
        elif len(exact) >= SHORT and loose in by_loose:
            twin, kind = by_loose[loose][0], "the same operations"
        elif len(exact) >= 2 * SHORT and first:
            votes = collections.Counter(i for k in range(len(loose) - 3) for i in grams.get(loose[k:k + 4], ()) if len(grams[loose[k:k + 4]]) < 400)
            best = max(((difflib.SequenceMatcher(None, loose, first[i][2], False).ratio(), first[i][0]) for i, _ in votes.most_common(8)), default=(0, ""))
            if best[0] >= ALIKE:
                twin, kind = best[1], "alike, %d%%" % (100 * best[0])
        return module, address & ~1, name, path, why, size, len(exact), "online" if ONLINE.search(path) or ONLINE.search(name) else "", twin, kind

    with ThreadPoolExecutor(build.WORKERS) as pool:
        rows = sorted(pool.map(look, functions), key=lambda r: (r[0], r[1]))
    with open(OUTPUT, "w", encoding="utf-8", newline="\n") as out:
        out.write("module\taddress\tname\tfile\twhy\tbytes\tinstructions\tonline\tfirst game\thow alike\n")
        for r in rows:
            out.write("%s\t%08X\t%s\t%s\t%s\t%d\t%d\t%s\t%s\t%s\n" % r)
    def total(rows):
        kinds = collections.Counter("same" if r[9].startswith("the same") else "alike" if r[9] else "" for r in rows)
        return "%4d functions, %7d bytes; in the first game %d the same and %d alike" % (len(rows), sum(r[5] for r in rows), kinds["same"], kinds["alike"])
    print("left       ", total([r for r in rows if not r[7]]))
    print("online     ", total([r for r in rows if r[7]]))
    groups = collections.defaultdict(list)
    for r in rows:
        if not r[7]:
            groups[r[4].split(":")[0]].append(r)
            groups["  " + "/".join(r[3].split("/")[:4 if "/boss/" in r[3] else 3])].append(r)
    for k in sorted(groups):
        print("%-48s %s" % (k, total(groups[k])))


if __name__ == "__main__":
    main()
