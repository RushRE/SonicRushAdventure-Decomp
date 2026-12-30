"""Sonic Rush Adventure equivalence check: the names that the game's C uses and no C defines.

    py tools/equiv/undefined.py [N]     by the assembly file that has them, N names of each (4 unless told)

Reads the objects compile.py leaves in build/equiv/obj.

Version 0.2, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import glob
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compile as build

THREADS = 6
LABEL = re.compile(r"^\s*(?:(?:arm|thumb|non_word_aligned_thumb|local_arm|local_thumb)_func_start\s+(\S+)|([A-Za-z_]\w*):)", re.M)


def names(path):
    return path, subprocess.run([build.TOOLCHAIN + "nm", path], capture_output=True, text=True).stdout


def main():
    shown = int(sys.argv[1]) if len(sys.argv) > 1 else 4
    defined, used = set(), set()
    with ThreadPoolExecutor(THREADS) as pool:
        for _, text in pool.map(names, glob.glob("build/equiv/obj/src_*.o")):
            for line in text.splitlines():
                kind, name = line.split()[-2:]
                if kind in "Uw":
                    used.add(name)
                elif kind.isupper():
                    defined.add(name)
    where = {}
    for root in ("asm", "lib"):
        for path in glob.glob(root + "/**/*.s", recursive=True):
            for m in LABEL.finditer(open(path, encoding="utf8", errors="replace").read()):
                where.setdefault(m[1] or m[2], (path.replace("\\", "/"), bool(m[1])))
    groups = collections.defaultdict(list)
    for name in sorted(used - defined):
        groups[where.get(name, ("?", False))].append(name)
    for (path, function), found in sorted(groups.items(), key=lambda g: (g[0][0].startswith("lib"), g[0])):
        print(len(found), "functions" if function else "data/other", path, " ".join(found[:shown]))


if __name__ == "__main__":
    main()
