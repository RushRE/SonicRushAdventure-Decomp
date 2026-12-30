"""Sonic Rush Adventure equivalence check: put the C written for an assembly file in the project.

    py tools/equiv/adopt.py asm/x.s DRAFT.c src/y.c [RENAMES.txt]

DRAFT.c is the whole new C file, with its functions written plainly. Each one that has its assembly in asm/x.s
becomes a NONMATCH_FUNC, the project's form for C that isn't proved byte for byte: the C under NON_MATCHING and the
original instructions under #else, so the matching build stays as it was. The new file takes the old one's place in
arm9.lsf and asm/x.s is removed.

RENAMES.txt has a line "old new" for each name that changes; it changes in the whole tree. A line "file OLD NEW"
moves a file (a header) and the lines that include it.

The addresses of the functions and of the data go to tools/equiv/places.tsv, which symbols.py reads: the C says nothing of them.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import symbols

PLACES = "tools/equiv/places.tsv"
TREE = (".s", ".c", ".cpp", ".h", ".hpp", ".inc", ".lsf")
FUNCTION = re.compile(r"^[ \t]*(arm|thumb)_func_start\s+(\S+)[ \t]*\n(.*?)^[ \t]*(?:arm|thumb)_func_end\s+\S+", re.M | re.S)


def encoding(path):
    """One of the files is UTF-16; it stays so."""
    return "utf-16" if os.path.exists(path) and open(path, "rb").read(2) == b"\xff\xfe" else "utf-8"


def read(path):
    with open(path, encoding=encoding(path), newline="") as f:
        return f.read().replace("\r\n", "\n")


def write(path, text):
    os.makedirs(os.path.dirname(path) or ".", exist_ok=True)
    form = encoding(path)
    with open(path, "w", encoding=form, newline="\n") as f:
        f.write(text)


def tree():
    """The files of the project a name can be in."""
    for top in ("asm", "src", "include", "sub", "."):
        for folder, folders, files in os.walk(top):
            if top == ".":
                folders[:] = []
            for file in files:
                if file.endswith(TREE):
                    yield os.path.normpath(os.path.join(folder, file)).replace("\\", "/")


def body(lines):
    """A function's instructions as the compiler's own assembler takes them: literals by name, no pool."""
    out, pool = [], False
    for line in lines.split("\n"):
        text = line.split("//")[0].rstrip()
        if m := re.match(r"(\s*ldr\S*\s+\w+,\s*)_\w+\s*//\s*(=.*?)\s*$", line):
            text, pool = m[1] + m[2].replace("=0x0000", "=0x0000"), False
        elif re.match(r"\s*\.align", line):
            continue
        elif re.match(r"_\w+:\s*\.word", line):
            continue
        elif re.match(r"\S+:\s*//\s*0x[0-9A-F]{8}\s*$", line) and not line.startswith("_0"):
            continue
        elif re.match(r"_\w+:\s*//\s*jump table", line):
            text = line.split(":")[0] + ":"
        if text.strip():
            out.append(text)
    return "\n".join(out)


def fold(draft, functions):
    """The draft with the assembly of each function beside its C; and the names that were found."""
    found = []
    for name, (thumb, text) in functions.items():
        m = re.search(r"^(?P<comment>(?://[^\n]*\n)*)(?![\s#/{}])(?P<head>[^\n;=]*\b%s\([^;{]*\))\n\{\n(?P<c>.*?)^\}$" % re.escape(name), draft, re.M | re.S)
        if not m:
            continue
        found.append(name)
        c = m["c"].rstrip("\n")
        head = re.sub(r"^static\s+", "", m["head"])
        new = "NONMATCH_FUNC %s\n{\n#ifdef NON_MATCHING\n%s\n#else\n    // clang-format off\n%s\n// clang-format on\n#endif\n}" % (head, c, body(text))
        if thumb:
            new = "#include <nitro/code16.h>\n" + m["comment"] + new + "\n#include <nitro/codereset.h>"
        else:
            new = m["comment"] + new
        draft = draft[:m.start()] + new + draft[m.end():]
    return draft, found


def main():
    old, draft_path, new = sys.argv[1:4]
    renames, moves = {}, {}
    if len(sys.argv) > 4:
        for line in read(sys.argv[4]).split("\n"):
            parts = line.split("#")[0].split()
            if len(parts) == 3 and parts[0] == "file":
                moves[parts[1]] = parts[2]
            elif len(parts) == 2:
                renames[parts[0]] = parts[1]
    text = read(old)
    # The data can come before the functions.
    data = FUNCTION.sub("", text[m.start():]) if (m := re.search(r"^\s*\.(data|rodata|bss)\b", text, re.M)) else ""
    everything = {}
    for path in tree():
        everything[path] = read(path)
    known = set(re.findall(r"\b[A-Za-z_]\w*\b", "\n".join(t for path, t in everything.items() if path not in moves)))
    for name, other in renames.items():
        if other in known and name in known and not renames.get(other):
            sys.exit("%s is taken already" % other)
    pattern = re.compile(r"\b(%s)\b" % "|".join(sorted(map(re.escape, renames), key=len, reverse=True))) if renames else None
    includes = {a.split("include/", 1)[-1]: b.split("include/", 1)[-1] for a, b in moves.items()}

    def change(t):
        if pattern:
            t = pattern.sub(lambda m: renames[m[1]], t)
        for a, b in includes.items():
            t = t.replace("<%s>" % a, "<%s>" % b)
        return t

    text = change(text)
    functions = {m[2]: (m[1] == "thumb", m[3]) for m in FUNCTION.finditer(text)}
    folded, found = fold(read(draft_path), functions)
    left = [n for n in functions if n not in found]
    if left:
        sys.exit("without C in the draft: " + ", ".join(left))
    # Where they are, before the names change.
    saved = json.load(open(symbols.OUTPUT, encoding="utf-8"))
    back = {b: a for a, b in renames.items()}
    module = next(m for m, objects in symbols.link_order().items() if old[:-2].lower() in (o.lower() for o in objects))
    places = []
    for name, (thumb, lines) in functions.items():
        stated = re.search(r"^%s:\s*//\s*0x([0-9A-F]{8})" % re.escape(name), lines, re.M)
        address = int(stated[1], 16) | thumb if stated else saved["modules"][module].get(back.get(name, name))
        if address is None:
            sys.exit("no address for " + name)
        places.append((module, address, new, name))
    # A label of the data that doesn't say its address has the one the symbols found for it.
    for m in re.finditer(r"^([A-Za-z]\w*):(?:\s*//\s*0x([0-9A-F]{8}))?", data, re.M):
        address = int(m[2], 16) if m[2] else saved["modules"][module].get(m[1])
        if address is None:
            sys.exit("no address for the data " + m[1])
        places.append((module, address, new, renames.get(m[1], m[1])))
    for path, t in everything.items():
        changed = change(t)
        if path == "arm9.lsf":
            changed = re.sub(re.escape(old[:-2]) + r"\.o", new.rsplit(".", 1)[0] + ".o", changed, flags=re.I)
        if path in moves:
            write(moves[path], changed)
            os.remove(path)
        elif changed != t and path != old:
            write(path, changed)
    write(new, folded.rstrip("\n") + "\n")
    os.remove(old)
    lines = [change(line) for line in (read(PLACES).split("\n") if os.path.exists(PLACES) else []) if line]
    write(PLACES, "\n".join(lines + ["%s\t%08X\t%s\t%s" % p for p in places]) + "\n")
    for names in saved["modules"].values():
        for key in list(names):
            if (other := change(key)) != key:
                names[other] = names.pop(key)
    saved["origin"] = {change(k): v for k, v in saved["origin"].items()}
    for m, address, _, name in places:
        saved["modules"][m][name] = address
    with open(symbols.OUTPUT, "w", encoding="utf-8", newline="\n") as out:
        json.dump(saved, out, indent=0)
    print("%s: %d functions%s" % (new, len(functions), "; and data: " + " ".join(p[3] for p in places[len(functions):]) if data else ""))


if __name__ == "__main__":
    main()
