"""Sonic Rush Adventure equivalence check: do the C's tables and variables hold what the ROM's do?

check.py points the C at the ROM's own data, so it says nothing of the values written in the C. This compares them byte
by byte, wherever the place in the ROM of a variable is known. What a pointer points at counts too: a place in the ROM,
or a string, which has to be the same one.

    py tools/equiv/data.py                  every variable with a value
    py tools/equiv/data.py NAME|FILE ...    only these
    py tools/equiv/data.py --control        the check's own test: a bit changed in each one, which has to be found
    py tools/equiv/data.py --learn          first look for the places that aren't known, and keep them

A place that isn't known is learned from a pointer to it in a table that is the ROM's in the rest, or from what the
variable holds, if it is in one place of its module only. They go to places.tsv and to the map.

It needs build/equiv/symbols.json and the compiled objects, as check.py does.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import json
import re
import struct
import sys

import check
import elf
import symbols


ENOUGH = 12  # bytes a variable has to have for what it holds to tell its place


class Data(check.Blob):
    """What an object's variables hold, linked as a function's blob is."""

    def __init__(self, project, module, source):
        self.project, self.module, self.e = project, module, project.objects[source]
        self.doubtful, self.places, self.used, self.private = (), {}, set(), {}
        self.target = project.target_of[source]
        self.data, self.placed, self.unknown, self.is_variable = bytearray(), {}, {}, {}


def is_string(section):
    return section.name.startswith(".rodata") and ".str" in section.name


def compare(data, module, symbol, address, flip=None, pointers=True):
    """'' if the variable is the ROM's, or what differs."""
    section = data.e.sections[symbol.section]
    at = data.place(section) + symbol.value
    ours = bytearray(data.data[at:at + symbol.size])
    if flip is not None:
        ours[flip // 8] ^= 1 << flip % 8
    block = module.data[address - module.base:address - module.base + symbol.size]
    if len(block) < len(ours):
        block = bytes(block) + b"\0" * (len(ours) - len(block))
    strings, targets = {}, {}
    for where, kind, target, _ in section.relocations:
        if symbol.value <= where < symbol.value + symbol.size and kind in (2, 38):
            targets[where - symbol.value] = symbols.variable_name(target, data.e)
            if 0 < target.section < 0xFF00 and is_string(data.e.sections[target.section]):
                strings[where - symbol.value] = True
    i = 0
    while i < len(ours):
        if i in targets and not pointers:
            i += 4
        elif i in strings:
            word, theirs = struct.unpack_from("<I", ours, i)[0], struct.unpack_from("<I", block, i)[0]
            start = word - check.BLOB_BASE
            if not 0 <= start < len(data.data) or not module.base <= theirs < module.end:
                return "+%X: %08X against %08X" % (i, word, theirs)
            text = bytes(data.data[start:data.data.index(b"\0", start) + 1])
            if module.data[theirs - module.base:theirs - module.base + len(text)] != text:
                return "+%X: another string than %r" % (i, text)
            i += 4
        elif i in targets and targets[i].startswith("SDK_OVERLAY"):
            i += 4  # an overlay's number, which the linker gives
        elif i in targets and ours[i:i + 4] != block[i:i + 4]:
            return "+%X: %s is at %08X, not %08X" % ((i, targets[i]) + struct.unpack("<2I", ours[i:i + 4] + block[i:i + 4]))
        elif ours[i] != block[i]:
            return "+%X: %02X against %02X" % (i, ours[i], block[i])
        else:
            i += 1
    return ""


def variables(project, module, source):
    """The variables of a file that have a value: [(name, key in the map, symbol)]."""
    e, result = project.objects[source], []
    for s in e.symbols:
        if s.kind == elf.STT_OBJECT and s.size and 0 < s.section < 0xFF00 and e.sections[s.section].kind != elf.SHT_NOBITS:
            name = symbols.variable_name(s, e)
            if not name.startswith("_ZTV"):  # a class's table of virtual functions, which each compiler lays out its own way
                result.append((name, symbols.symbol_key(project.table, project.target_of[source], s, e), s))
    return result


def words(e, symbol):
    """The pointers of a variable: {offset in it: the symbol pointed at}."""
    return {where - symbol.value: target for where, kind, target, _ in e.sections[symbol.section].relocations
            if kind in (2, 38) and symbol.value <= where < symbol.value + symbol.size}


def search(module, e, symbol):
    """The only place of a module with what a variable holds, or None. What its pointers have isn't looked at."""
    data, pointers = e.sections[symbol.section].data[symbol.value:symbol.value + symbol.size], words(e, symbol)
    pattern, i, plain = b"", 0, 0
    while i < len(data):
        if i in pointers:
            pattern, i = pattern + b"....", i + 4
        else:
            pattern, i, plain = pattern + re.escape(data[i:i + 1]), i + 1, plain + (data[i] != 0)
    if len(data) - 4 * len(pointers) < ENOUGH or plain < 4:
        return None
    align = min(4, e.sections[symbol.section].align) if len(data) % 4 == 0 else 1
    found = [m.start() for m in re.finditer(b"(?s)(?=" + pattern + b")", bytes(module.data)) if m.start() % max(1, align) == 0]
    return module.base + found[0] if len(found) == 1 else None


def learn(project, modules):
    """Find places until there are no more, and keep them."""
    table, lines = project.table, []
    saved = json.load(open(symbols.OUTPUT, encoding="utf-8"))

    def keep(module, source, name, key, address, how):
        home = table.module_at(address, module)
        table.found[home][key] = address
        saved["origin"][home + ":" + key] = "data"
        if not re.search(r"\.\d+$", name):  # GCC's number for a static of a function changes with the file
            lines.append("%s\t%08X\t%s\t%s\n" % (home, address, source, name))
        print("learned          %-10s %08X %s, from %s" % (home, address, name, how))

    every = [(m, s, v) for m, s in project.targets for v in variables(project, m, s)]
    news = True
    while news:
        news = False
        for module, source, (name, key, s) in every:
            e = project.objects[source]
            address = table.get(module, key)
            good = address is not None and not compare(Data(project, module, source), modules[table.module_at(address, module)], s, address, pointers=False)
            if not good:
                found = search(modules[module], e, s)
                if found is None:
                    continue
                keep(module, source, name, key, found, "what it holds" + (", not %08X" % address if address else ""))
                address, news = found, True
            owner = modules[table.module_at(address, module)]
            for at, target in words(e, s).items():
                other = symbols.variable_name(target, e)
                other_key = symbols.symbol_key(table, project.target_of[source], target, e)
                there = owner.word(address + at)
                addend = struct.unpack_from("<I", e.sections[s.section].data, s.value + at)[0]
                if other and there and not addend and not other.startswith("SDK_") and table.get(module, other_key) is None:
                    keep(module, source, other, other_key, there, name)
                    news = True
    with open(symbols.PLACES, "a", encoding="utf-8", newline="\n") as out:
        out.writelines(lines)
    saved["modules"] = {m: dict(sorted(d.items())) for m, d in table.found.items()}
    with open(symbols.OUTPUT, "w", encoding="utf-8", newline="\n") as out:
        json.dump(saved, out, indent=0)


def main():
    chosen = {a.replace("\\", "/") for a in sys.argv[1:] if not a.startswith("--")}
    project, control = check.prepare(), "--control" in sys.argv
    modules = {m.name: m for m in project.modules}
    if "--learn" in sys.argv:
        learn(project, modules)
    count, size, found = collections.Counter(), 0, 0
    for module, source in project.targets:
        data = None
        for name, key, s in variables(project, module, source):
            if chosen and not chosen & {name, source}:
                continue
            data = data or Data(project, module, source)
            address = project.table.get(module, key)
            if address is None:
                count["no place"] += 1
                if chosen:
                    print("no place         %s" % name)
                continue
            owner = project.table.module_at(address, module)
            difference = compare(data, modules[owner], s, address)
            count["differs" if difference else "same"] += 1
            size += 0 if difference else s.size
            if difference:
                print("differs          %-10s %-50s %s  %s" % (module, name, source, difference))
            elif control:
                found += bool(compare(data, modules[owner], s, address, hash((name, 1)) % (s.size * 8)))
    print("data: %d variables the same as the ROM's (%d bytes), %d differ, %d without a known place" % (
        count["same"], size, count["differs"], count["no place"]))
    if control:
        print("control: a bit changed in each of the %d that are the same, %d found" % (count["same"], found))


if __name__ == "__main__":
    main()
