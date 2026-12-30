"""Sonic Rush Adventure equivalence check: is the C the same as the original?

Takes each function from the compiled C, points everything it refers to at the ROM's own addresses, and
has the engine run it and the original over the same cases (engine.cpp says what is compared).

    py tools/equiv/check.py                      every function written in C
    py tools/equiv/check.py NAME|FILE ...        only these
    py tools/equiv/check.py --control [...]      the check's own test: a fault in each C, which has to be found

It needs build/equiv/rom.nds, prepare.py, compile.py, symbols.py and the engine, in that order.
Results: build/equiv/results.tsv, one line a function.

    same                 every case agrees
    differs              the first difference is given
    no case              the original finished no case
    nothing to compare   no case showed a call, a write or a result
    unknown address      the C uses a name symbols.py has no address for, and that is where they differ

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import glob
import json
import os
import random
import re
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compile as build
import dwarf
import elf
import rom
import symbols

ROM = "build/equiv/rom.nds"
ENGINE = os.path.abspath("build/equiv/engine" + (".exe" if os.name == "nt" else ""))
RESULTS = "build/equiv/results.tsv"
BLOB_BASE, NATIVE_BASE = 0x03000000, 0x03F00000  # engine.cpp
# Where a function with no known address is said to be: the difference then names it.
NOWHERE = 0x70000000
LONG = 16  # times the limits of the engine for the functions that are longer than them
TOO_LONG = ("too many calls", "too many instructions")

# The helpers GCC calls, by the number engine.cpp's native() gives them.
HELPERS = [["__aeabi_idiv", "__divsi3"], ["__aeabi_uidiv", "__udivsi3"], ["__aeabi_ldivmod", "__divdi3"], ["__aeabi_uldivmod", "__udivdi3"],
           ["__muldi3"], ["__ashldi3"], ["__lshrdi3"], ["__ashrdi3"],
           ["memcpy", "__aeabi_memcpy", "__aeabi_memcpy4", "__aeabi_memcpy8"], ["memmove", "__aeabi_memmove", "__aeabi_memmove4"],
           ["memset"], ["__aeabi_memset", "__aeabi_memset4", "__aeabi_memset8"], ["__aeabi_memclr", "__aeabi_memclr4", "__aeabi_memclr8"],
           ["__addsf3"], ["__subsf3"], ["__mulsf3"], ["__divsf3"], ["__floatsisf"], ["__floatunsisf"], ["__fixsfsi"],
           ["__fixunssfsi"], ["__aeabi_fcmpeq"], ["__aeabi_fcmplt"], ["__aeabi_fcmple"], ["__aeabi_fcmpge"], ["__aeabi_fcmpgt"],
           ["__adddf3"], ["__subdf3"], ["__muldf3"], ["__divdf3"], ["__extendsfdf2"], ["__truncdfsf2"], ["__floatsidf"],
           ["__floatunsidf"], ["__fixdfsi"], ["__fixunsdfsi"], ["__modsi3"], ["__umodsi3"], ["__moddi3"], ["__umoddi3"],
           ["__eqsf2", "__nesf2", "__ltsf2", "__lesf2"], ["__gtsf2", "__gesf2"], ["__eqdf2", "__nedf2", "__ltdf2", "__ledf2"], ["__gtdf2", "__gedf2"]]
NATIVE = {name: NATIVE_BASE + 4 * i for i, names in enumerate(HELPERS) for name in names}
# The original's own library (mwcc's runtime, lib/asm/ARM9/msl.s) runs, as GCC's helpers do.
# A function of it that has no end of its own and goes on into the next one: its range takes both.
RUNS_ON = {"_u32_div_f": "_u32_div_not_0_f"}


class Project:
    """The ROM's modules, the map and the compiled objects."""

    def __init__(self):
        self.modules = rom.load(ROM)
        self.table = symbols.Map(self.modules)
        saved = json.load(open(symbols.OUTPUT, encoding="utf-8"))
        self.table.found = saved["modules"]
        self.table.shared = set(saved["shared"])
        self.sources = {s.rsplit(".", 1)[0].lower(): s for s in build.sources()}
        self.targets = list(dict.fromkeys((m, self.sources[t.lower()]) for m, ts in self.table.order.items() for t in ts if t.lower() in self.sources))
        self.target_of = {self.sources[t.lower()]: t for ts in self.table.order.values() for t in ts if t.lower() in self.sources}
        self.index = {m.name: i for i, m in enumerate(self.modules)}
        with ThreadPoolExecutor(build.WORKERS) as pool:
            loaded = pool.map(lambda s: (s, elf.Elf(build.object_of(s))), sorted({s for _, s in self.targets}))
            self.objects = dict(loaded)
            self.unset = {s: [elf.Elf(build.object_of(s) + ending) for ending in build.UNSET] for s in self.objects
                          if os.path.exists(build.object_of(s) + ".p")}
            self.prototypes = {}
            self.of_target = {}
            for source, found in zip(self.objects, pool.map(dwarf.prototypes, self.objects.values())):
                self.of_target[self.target_of[source]] = found
                for name, entry in found.items():
                    if name not in self.prototypes or (entry[3], entry[0] != dwarf.UNKNOWN) > (self.prototypes[name][3], self.prototypes[name][0] != dwarf.UNKNOWN):
                        self.prototypes[name] = entry
        for name in list(self.prototypes):  # a constructor is declared once and compiled under other names
            if m := re.match(r"(_ZN.*?)([CD])4(E.*)$", name):
                for number in "012":
                    self.prototypes.setdefault(m[1] + m[2] + number + m[3], self.prototypes[name])

    def prototype(self, name):
        """The prototype of a name in the map; a static's comes from its own file."""
        target, _, own = name.rpartition("|")
        return (self.of_target.get(target) or {}).get(own) or self.prototypes.get(own)

    def prototype_table(self):
        """The engine's list: (address, end, module, result, variadic, real, parameters)."""
        entries = {}
        for module, names in self.table.found.items():
            code = self.table.code[module]
            starts = sorted({a & ~1 for a in names.values()})
            following = dict(zip(starts, starts[1:]))  # a function's end, near enough: where the next name is
            for name, address in names.items():
                real = module == "arm9" and self.table.origin_is_code(name)
                known = self.prototype(name)
                if real:
                    # A division jumps into its own unrolled loop (add pc, pc, r2), past where a walk stops.
                    last = names.get(RUNS_ON.get(name), address) & ~1
                    end = max(code.walk(address & ~1, address & 1)[0], following.get(last, 0))
                    entries[module, address & ~1] = (address, end, self.index[module], dwarf.UNKNOWN, 0, 1, [])
                elif known and (module, address & ~1) not in entries:
                    entries[module, address & ~1] = (address, following.get(address & ~1, 0), self.index[module], known[0], int(known[2]), 0, known[1])
        return list(entries.values())



class Blob:
    """One C function linked by itself: its code first, then what it keeps private."""

    def __init__(self, project, module, source, symbol, doubtful=(), e=None, places=()):
        self.project, self.module, self.e = project, module, e or project.objects[source]
        self.doubtful = doubtful  # names whose address in the map isn't to be used (learn.py)
        self.places = dict(places)  # {name in the map: an address to try for it} (trial.py)
        self.used = set()         # the names in the map it refers to
        self.private = {}         # {name in the map: its offset in the blob} of the variables without an address
        self.target = project.target_of[source]
        self.data, self.placed, self.unknown = bytearray(), {}, {}
        self.is_variable = {}     # of the names in `unknown`, whether it isn't a function
        self.start = self.place(self.e.sections[symbol.section])
        self.entry = BLOB_BASE + self.start + symbol.value
        self.size = symbol.size
        # Which registers each call of the function passes arguments in, by the address it returns to.
        self.calls, notes = [], self.e.section(".equiv_calls")
        for where, _, s, _ in notes.relocations if notes else ():
            if s.section in self.placed and where % 8 == 0:
                offset, mask = struct.unpack_from("<2I", notes.data, where)
                self.calls.append((BLOB_BASE + self.placed[s.section] + s.value + offset, mask))
        # The same function with its unset variables filled, if its file has any (compile.py's UNSET).
        self.unset = []
        for other in () if e else project.unset.get(source, ()):
            for f in other.functions():
                if f.name == symbol.name:
                    self.unset.append(Blob(project, module, source, f, doubtful, other, places))

    def place(self, section):
        """Put a section of the object in the blob, and what it refers to; returns its offset."""
        if section.index in self.placed:
            return self.placed[section.index]
        self.data += b"\0" * (-len(self.data) % max(4, section.align))
        at = self.placed[section.index] = len(self.data)
        self.data += section.data if section.data else b"\0" * section.size
        for where, kind, symbol, _ in section.relocations:
            self.relocate(at + where, kind, symbol)
        return at

    def address(self, symbol):
        """Where a relocation's symbol is: in the ROM if it has a place there, or private to the blob."""
        name = symbols.variable_name(symbol, self.e)
        key = symbols.symbol_key(self.project.table, self.target, symbol, self.e)
        if name in NATIVE:
            return NATIVE[name]
        self.used.add(key)
        if key in self.places:
            return self.places[key]
        self.is_variable[name] = symbol.kind != elf.STT_FUNC and not (name in self.project.prototypes)
        if key and key not in self.doubtful and (found := self.project.table.get(self.module, key)) is not None:
            return found
        if 0 < symbol.section < 0xFF00:
            if name and symbol.kind != elf.STT_FUNC:
                self.unknown.setdefault(name, None)
            section = self.e.sections[symbol.section]
            if symbol.kind == elf.STT_FUNC and section.index not in self.placed and self.is_called_by_name(name):
                return self.nowhere(name)
            at = self.place(section)
            if name and symbol.kind != elf.STT_FUNC:
                self.private[key] = at + (0 if symbol.kind == elf.STT_SECTION else symbol.value)
            return BLOB_BASE + at + symbol.value
        return self.nowhere(name)

    def is_called_by_name(self, name):
        """A function of the C's own that the ROM has somewhere, though not where: an inline one runs in place."""
        entry = self.project.prototypes.get(name)
        return bool(entry and entry[3]) and not name.startswith("_Z") and name in self.project.linked

    def nowhere(self, name):
        """A place of its own for a name the ROM's place of isn't known."""
        return self.unknown.setdefault(name, NOWHERE + 16 * len(self.unknown)) or NOWHERE

    def relocate(self, at, kind, symbol):
        word = struct.unpack_from("<I", self.data, at)[0]
        here = BLOB_BASE + at
        target = self.address(symbol)
        if kind in (2, 38):    # ABS32, TARGET1
            word = word + target & 0xFFFFFFFF
        elif kind == 3:        # REL32
            word = word + target - here & 0xFFFFFFFF
        elif kind in (28, 29, 1):  # CALL, JUMP24, PC24
            if not -0x2000000 < target - here - 8 < 0x2000000:
                target = self.veneer(target)
            offset = target - here - 8 >> 2
            if target & 1:     # to Thumb: BLX, which only a BL can become
                if word >> 24 != 0xEB:
                    target = self.veneer(target)
                    offset = target - here - 8 >> 2
                    word = word & 0xFF000000 | offset & 0xFFFFFF
                else:
                    word = 0xFA000000 | (target & 2) << 23 | offset & 0xFFFFFF
            else:
                word = word & 0xFF000000 | offset & 0xFFFFFF
        elif kind not in (40, 42):  # V4BX, PREL31 change nothing here
            raise ValueError("relocation %d" % kind)
        struct.pack_into("<I", self.data, at, word)

    def veneer(self, target):
        """A jump out of a BL's reach: LDR PC, [PC, #-4]."""
        self.data += b"\0" * (-len(self.data) % 4)
        at = len(self.data)
        self.data += struct.pack("<2I", 0xE51FF004, target)
        return BLOB_BASE + at


def parameters_blob(parameters):
    return struct.pack("<B", len(parameters)) + b"".join(struct.pack("<BBH", *p) for p in parameters)


def read_limits():
    """limits.tsv: {function: {parameter: the values it can have, as the engine's limited() reads them}}."""

    def values(text):
        if "," in text:
            return 0x8000 | sum(1 << int(value) for value in text.split(","))
        count, _, step = text.partition("*")
        return int(count) | (int(step or 1) - 1) << 12

    result = collections.defaultdict(dict)
    for line in open("tools/equiv/limits.tsv", encoding="utf-8"):
        if line.strip() and not line.startswith("#"):
            name, number, text, _ = line.rstrip("\n").split("\t")
            result[name][int(number)] = values(text)
    return result


LIMITS = read_limits()


def limited(name, parameters):
    """The parameters with the limits stated for them, which go where a pointer has the size of what it points at."""
    return [(p[0], p[1], LIMITS[name][i]) if i in LIMITS.get(name, ()) else p for i, p in enumerate(parameters)]


def make_jobs(project, chosen):
    """The jobs for the C functions chosen: [(name, module, source, bytes, Blob, address)]."""
    result, skipped = [], collections.Counter()

    def one(item):
        module, source, f = item
        address = project.table.found[module].get(project.table.key(project.target_of[source], f.name, f.bind == elf.STB_LOCAL))
        if address is None:
            return f.name, module, source, None, None, None
        end, _, code = project.table.code[module].walk(address & ~1, address & 1)
        blob = Blob(project, module, source, f)
        kind, parameters, _, _ = project.prototypes.get(f.name, (dwarf.UNKNOWN, [], False, False))
        parameters = limited(f.name, parameters)
        return f.name, module, source, job_bytes(project, f.name, module, address, end, code, blob, kind, parameters), blob, address

    wanted = [(m, s, f) for m, s in project.targets for f in project.objects[s].functions()
              if not chosen or f.name in chosen or s in chosen or os.path.dirname(s) in chosen]
    with ThreadPoolExecutor(build.WORKERS) as pool:
        return list(pool.map(one, wanted))


def job_bytes(project, name, module, address, end, code, blob, kind, parameters):
    title = ("%s:%s" % (module, name)).encode()
    data = bytes(blob.data) if blob else b""
    return b"".join([struct.pack("<I", len(title)), title, struct.pack("<3I2B", address & ~1, end, blob.entry if blob else 0,
                    project.index[module], kind), parameters_blob(parameters), struct.pack("<I", len(data)), data,
                    struct.pack("<I%dI" % len(code), len(code), *[a | address & 1 for a in code]),
                    calls_bytes(blob), objects_bytes(blob), struct.pack("<I", len(blob.unset) if blob else 0),
                    *[struct.pack("<2I", b.entry, len(b.data)) + bytes(b.data) + calls_bytes(b) for b in (blob.unset if blob else ())]])


def objects_bytes(blob):
    """The private variables and tables of a blob, which end where another thing starts; strings end by themselves."""
    objects = []
    for s in blob.e.symbols if blob else ():
        if s.kind == elf.STT_OBJECT and s.size and s.section in blob.placed:
            objects.append((BLOB_BASE + blob.placed[s.section] + s.value, s.size))
    return struct.pack("<I", len(objects)) + b"".join(struct.pack("<2I", *o) for o in objects)


def calls_bytes(blob):
    calls = blob.calls if blob else ()
    return struct.pack("<I", len(calls)) + b"".join(struct.pack("<2I", *c) for c in calls)


def run_engine(project, jobs, label="jobs", workers=build.WORKERS, mode=(), long=1):
    """Run the engine over job bytes; returns its lines as lists of fields."""
    modules = [*project.modules, *project.modules[0].blocks]
    parts = [struct.pack("<2I", 0x31565145, len(modules))]
    for m in modules:
        parts += [struct.pack("<3I", m.base, m.end + m.bss, len(m.data)), m.data]
    entries = project.prototype_table()
    parts.append(struct.pack("<I", len(entries)))
    for address, end, module, result, variadic, real, parameters in entries:
        parts.append(struct.pack("<2I4B", address, end, module, result, variadic, real) + parameters_blob(parameters))
    parts.append(struct.pack("<I", len(jobs)))
    path = "build/equiv/%s" % label
    with open(path + ".bin", "wb") as out:
        out.write(b"".join(parts + jobs))
    subprocess.run([ENGINE, path + ".bin", path + ".out", str(workers), *mode], check=True, env={**os.environ, "EQUIV_LONG": str(long)})
    lines = [line.rstrip("\n").split("\t") for line in open(path + ".out", encoding="utf-8")]
    # The functions whose every run is longer than the engine's limits go again with higher ones.
    again = [i for i, line in enumerate(lines) if long == 1 and line[1] == "no case" and line[5] in TOO_LONG]
    if again:
        for i, line in zip(again, run_engine(project, [jobs[i] for i in again], label + "-long", workers, mode, LONG)):
            lines[i] = line
    return lines


def fault(blob, rng):
    """The blob with one instruction of the function changed so that it does something else.

    A constant, an offset, a condition or an operation: what a wrong line of C would have changed.
    """
    data, places = bytearray(blob.data), []
    first = blob.entry - BLOB_BASE
    # Literals aren't instructions: the object marks where each kind starts ($a, $d; ARM IHI 0044, 4.5.5).
    marks = sorted((blob.placed[s.section] + s.value, s.name) for s in blob.e.symbols
                   if s.name in ("$a", "$d") and s.section in blob.placed)
    literals = [(a, b) for (a, name), (b, _) in zip(marks, marks[1:] + [(len(data), "")]) if name == "$d"]
    for at in range(first, first + blob.size - 3, 4):
        if any(a <= at < b for a, b in literals):
            continue
        w = struct.unpack_from("<I", data, at)[0]
        cond, group = w >> 28, w >> 25 & 7
        if cond == 15:
            continue
        rn, rd = w >> 16 & 15, w >> 12 & 15
        if group == 1 and w >> 23 & 3 != 2 and rn != 13 and rd not in (13, 15):
            places.append((at, w ^ 1))                                 # the constant of an operation
        elif group == 1 and w >> 20 & 0x1F == 0x15:
            places.append((at, w ^ 1))                                 # the constant of a comparison
        elif group == 2 and rn not in (13, 15) and w >> 22 & 1 == 0:
            places.append((at, w ^ 4))                                 # the offset of a word in a struct
        elif group == 5 and cond < 14 and not w >> 24 & 1:
            places.append((at, w ^ 1 << 28))                           # the sense of a branch
        elif group == 0 and w >> 21 & 15 in (2, 4) and w >> 4 & 9 != 9 and rn not in (13, 15):
            places.append((at, w ^ 6 << 21))                           # an addition for a subtraction
    if not places:
        return None
    at, w = rng.choice(places)
    before = struct.unpack_from("<I", data, at)[0]
    struct.pack_into("<I", data, at, w)
    changed = Blob.__new__(Blob)
    changed.__dict__.update(blob.__dict__)
    changed.data = data
    changed.fault = "+%X %08X -> %08X" % (at - first, before, w)
    return changed


def nonmatching():
    """The functions the project keeps in assembly beside their C: {(source, name)}."""
    found = set()
    for source in build.sources():
        for m in re.finditer(r"^NONMATCH_FUNC\s+(.*)$", build.read(source), re.M):
            found.add((source, re.sub(r"\(.*", "", m[1]).split()[-1].lstrip("*&")))
    return found


def prepare():
    project = Project()
    in_assembly = set(re.findall(r"^(?:\s*(?:arm|thumb)_func_start\s+|\s*\.type\s+)([\w$.]+)", open("lib/asm/ARM9/msl.s", encoding="utf-8").read(), re.M))
    project.table.origin_is_code = lambda name: name in in_assembly
    # A RUSH_INLINE too big for GCC to expand is a function in the object, and still runs in place.
    texts = map(build.read, [*project.objects, *glob.glob("include/**/*.h", recursive=True)])
    inline = {name for text in texts for name in re.findall(r"^RUSH_INLINE\s[^;{(]*?(\w+)\s*\(", text, re.M)}
    project.linked = {f.name for s in project.objects for f in project.objects[s].functions()} - inline
    return project


def report(rows, title):
    count = collections.Counter(r["status"] for r in rows)
    executed, total = sum(r["executed"] for r in rows), sum(r["instructions"] for r in rows)
    print("%s: %d functions: %s; the cases ran %d of %d instructions (%.1f%%)" % (
        title, len(rows), ", ".join("%d %s" % (v, k) for k, v in count.most_common()), executed, total, 100 * executed / max(1, total)))


def main():
    arguments = [a.replace("\\", "/") for a in sys.argv[1:] if not a.startswith("--") and not a.isdigit()]
    project = prepare()
    jobs = make_jobs(project, set(arguments))
    ready = [j for j in jobs if j[3]]
    if "--control" in sys.argv:
        return control(project, ready)
    lines = run_engine(project, [j[3] for j in ready])
    beside, rows = nonmatching(), []
    for (name, module, source, _, blob, address), line in zip(ready, lines):
        status, detail = line[1], line[5]
        if status == "differs" and (m := re.search(r"\b(7[0-9A-F]{7})\b", detail)) and int(m[1], 16) in blob.unknown.values():
            status = "unknown address"
            detail = next(n for n, a in blob.unknown.items() if a == int(m[1], 16)) + ": " + detail
        rows.append({"name": name, "module": module, "source": source, "address": address, "status": status, "cases": int(line[2]),
                     "executed": int(line[3]), "instructions": int(line[4]), "detail": detail, "missed": line[6],
                     "beside": (source, name) in beside})
    for name, module, source, job, _, _ in jobs:
        if not job:
            rows.append({"name": name, "module": module, "source": source, "address": 0, "status": "not in the ROM", "cases": 0, "executed": 0,
                         "instructions": 0, "detail": "", "missed": "", "beside": (source, name) in beside})
    written = ["\t".join(str(x) for x in ("%08X" % r["address"], r["module"], r["name"], r["source"], r["status"], r["cases"], r["executed"],
                                          r["instructions"], "NONMATCH" if r["beside"] else "", r["detail"], r["missed"])) + "\n" for r in rows]
    if arguments:  # only some of them: the others stay as the last check left them
        place = lambda line: tuple(line.split("\t")[i] for i in (0, 1, 3))
        again = {place(line) for line in written}
        written = [line for line in open(RESULTS, encoding="utf-8") if place(line) not in again] + written
    with open(RESULTS, "w", encoding="utf-8", newline="\n") as out:
        out.writelines(written)
    here = [r for r in rows if r["status"] != "not in the ROM"]
    report([r for r in here if not r["beside"]], "C that matches")
    report([r for r in here if r["beside"]], "C beside its assembly (NONMATCH_FUNC)")
    if arguments:
        for r in rows:
            print("%-16s %-50s %3d cases, %d of %d  %s" % (r["status"], r["name"], r["cases"], r["executed"], r["instructions"], r["detail"]))


def control(project, ready):
    """Each function that passed the last check, with a fault put in: how many are found, and the ones that aren't."""
    status = {(r[1], r[3], r[2]): r[4] for r in (line.split("\t") for line in open(RESULTS, encoding="utf-8"))}
    lines = [[name, status.get((module, source, name))] for name, module, source, _, _, _ in ready]
    rng, jobs, places = random.Random(1), [], []
    part = next((int(a) for a in sys.argv[1:] if a.isdigit()), 1)  # one function of each so many
    for (name, module, source, _, blob, address), line in zip(ready, lines):
        if line[1] != "same" or rng.randrange(part):
            continue
        changed = fault(blob, rng)
        if changed is None:
            continue
        end, _, code = project.table.code[module].walk(address & ~1, address & 1)
        kind, parameters, _, _ = project.prototypes.get(name, (dwarf.UNKNOWN, [], False, False))
        jobs.append(job_bytes(project, name, module, address, end, code, changed, kind, parameters))
        places.append((module, name, changed.fault))
    lines = run_engine(project, jobs, "control")
    missed = [(p, l) for p, l in zip(places, lines) if l[1] != "differs"]
    print("control: %d functions with a fault, %d found (%.1f%%)" % (len(jobs), len(jobs) - len(missed), 100 * (1 - len(missed) / max(1, len(jobs)))))
    with open("build/equiv/control.tsv", "w", encoding="utf-8", newline="\n") as out:
        for (module, name, at), line in missed:
            out.write("%s\t%s\t%s\t%s\t%s of %s\n" % (module, name, at, line[1], line[3], line[4]))


if __name__ == "__main__":
    main()
