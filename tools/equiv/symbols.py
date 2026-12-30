"""Sonic Rush Adventure equivalence check: where every function and variable is in the ROM.

The decompilation has no map file, so the addresses are recovered from what can be checked:

1. The assembly states the address of its labels in a comment, and of its branch targets in their names.
2. An instruction of the assembly that names something (a call, a literal) is read in the ROM at its own
   address: what it points at there is that name's address.
3. The linker laid the functions out in the order of arm9.lsf and of the source, so the C functions
   between two known ones are the ones the code itself shows there, found by following its branches.
4. What only the C names (its variables, libraries nothing in assembly calls) is found by elimination:
   when one name of a function has no address and one address of its code has no name, they are the same,
   if the other functions that use either agree.

Every name that more than one place gives an address to has to get the same one, and the calls of each C
function are compared with those of the code it was matched to; what disagrees is reported, not hidden.

    py tools/equiv/symbols.py ROM [-v]          build the map: build/equiv/symbols.json

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import bisect
import collections
import json
import os
import re
import struct
import sys
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compile as build
import elf
import rom

OUTPUT = "build/equiv/symbols.json"
PLACES = "tools/equiv/places.tsv"  # adopt.py writes it
LABEL = re.compile(r"^\s*([A-Za-z_][\w@$.]*):\s*(?:(?://|;|@)\s*0x([0-9A-Fa-f]{8}))?")
ADDRESS_LABEL = re.compile(r"^_(0[12][0-9A-F]{6})$")
START = re.compile(r"^\s*(?:(non_word_aligned)_)?(?:local_)?(arm|thumb)_(?:local_)?func_start\s+(\S+)")
NONMATCH = re.compile(r"^NONMATCH_FUNC\s+(.*)$")
REGISTER = r"(?:r\d+|sp|lr|pc|ip|sl|fp|sb)$"
CALL = re.compile(r"^(bl|blx)\s+(?!" + REGISTER + r")([A-Za-z_][\w@$.]*)$")
BRANCH = re.compile(r"^b(?:eq|ne|cs|hs|cc|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?\s+(_0[12][0-9A-F]{6})$")
LITERAL = re.compile(r"^ldr(?:eq|ne|cs|hs|cc|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le)?\s+\w+\s*,\s*=\s*\(?([A-Za-z_][\w@$.]*)\s*([+-]\s*(?:0x)?[0-9A-Fa-f]+)?\)?$")
DATA = re.compile(r"^\.(word|long|hword|short|byte|ascii|asciz|space|skip|balign|align)\b\s*(.*)$")
NAME = re.compile(r"^([A-Za-z_][\w@$.]*)\s*([+-]\s*(?:0x)?[0-9A-Fa-f]+)?$")


def link_order(path="arm9.lsf"):
    """{module: [object without its extension, ...]} in the order the linker script gives them."""
    order, module = {}, None
    for line in open(path, encoding="utf-8"):
        line = line.split("#")[0].strip()
        if m := re.match(r"(?:Static|Overlay)\s+(\w+)", line):
            module = order.setdefault(m[1], [])
        elif m := re.match(r"Object\s+(\S+)\.o", line):
            module.append(m[1])
        elif m := re.match(r"Library\s+(\S+)", line):
            module.append(m[1])
    return order


def number(text):
    """An assembler offset such as "+ 0x10", or 0 for none."""
    return int((text or "0").replace(" ", ""), 0)


class Code:
    """The little of ARM and Thumb that finding a function's end and its references takes."""

    def __init__(self, module):
        self.m = module

    def inside(self, address, size=4):
        return self.m.block(address, size) is not None

    def call(self, address, thumb):
        """Target of the BL or BLX at `address`, or None. A target in Thumb has bit 0 set."""
        if not self.inside(address):
            return None
        if thumb:
            first, second = self.m.half(address), self.m.half(address + 2)
            if first >> 11 != 0x1E or second >> 11 not in (0x1F, 0x1D):
                return None
            offset = ((first & 0x7FF) << 12 | (second & 0x7FF) << 1)
            offset -= (offset & 0x400000) << 1
            target = address + 4 + offset
            return target & ~3 if second >> 11 == 0x1D else target | 1
        w = self.m.word(address)
        if w >> 25 & 7 != 5:
            return None
        offset = (w & 0xFFFFFF) << 2
        offset -= (offset & 0x2000000) << 1
        if w >> 28 == 15:
            return address + 8 + offset + (w >> 23 & 2) | 1
        return address + 8 + offset if w >> 24 & 1 else None

    def literal(self, address, thumb):
        """Address of the literal an LDR from the PC at `address` reads, or None."""
        if thumb:
            w = self.m.half(address)
            return (address + 4 & ~3) + (w & 0xFF) * 4 if w >> 11 == 9 else None
        w = self.m.word(address)
        if w & 0x0F7F0000 != 0x051F0000:
            return None
        return address + 8 + (w & 0xFFF if w >> 23 & 1 else -(w & 0xFFF))

    def walk(self, start, thumb):
        """Follow the function at `start`: (its end, {call or literal address: target}, its instructions).

        The end is the first address after its code, tables and literals.
        """
        return (self.walk_thumb if thumb else self.walk_arm)(start)

    def walk_arm(self, start):
        seen, work, end, references = set(), [start], start, {}
        while work:
            at = work.pop()
            while at not in seen and self.inside(at) and at >= start:
                seen.add(at)
                end = max(end, at + 4)
                w = self.m.word(at)
                always = w >> 28 == 14
                target = self.call(at, False)
                pool = self.literal(at, False)
                if target is not None:
                    references[at] = target
                elif pool is not None and w >> 20 & 1:
                    if self.inside(pool):
                        end = max(end, pool + 4)
                        references[at] = self.m.word(pool)
                    if w >> 12 & 15 == 15 and always:
                        break
                elif w >> 24 & 15 == 10 and w >> 28 != 15:  # B
                    offset = (w & 0xFFFFFF) << 2
                    offset -= (offset & 0x2000000) << 1
                    where = at + 8 + offset
                    if where >= start and where - start < 0x10000:
                        work.append(where)
                    if always:
                        break
                elif w & 0x0FFFFFF0 == 0x079FF100 or w & 0x0FFFFFF0 == 0x008FF100:  # a switch: LDR/ADD PC, [PC, Rn, LSL #2]
                    count, back = None, at - 4
                    while count is None and back > at - 0x20:  # its bound: CMP Rn, #count
                        b = self.m.word(back)
                        if b & 0x0FF00000 == 0x03500000 and b >> 16 & 15 == w & 15:
                            shift = (b >> 8 & 15) * 2
                            count = ((b & 0xFF) >> shift | (b & 0xFF) << 32 - shift) & 0xFFFFFFFF
                        back -= 4
                    if count is None or count > 0x400:
                        break
                    for i in range(count + 1):
                        entry = at + 8 + 4 * i
                        if w & 0x0FFFFFF0 == 0x079FF100:
                            end = max(end, entry + 4)
                            work.append(self.m.word(entry))
                        else:
                            work.append(entry)
                    if always:
                        break
                elif always and (w & 0x0FFFFFF0 == 0x012FFF10 or w & 0x0E108000 == 0x08108000
                                 or w & 0x0DEFF000 == 0x01A0F000 or w & 0x0C10F000 == 0x0410F000):
                    break  # BX, LDM with PC, MOV PC, LDR PC
                at += 4
        return end, references, sorted(seen)

    def walk_thumb(self, start):
        seen, work, end, references = set(), [start], start, {}
        while work:
            at = work.pop()
            while at not in seen and self.inside(at) and at >= start:
                seen.add(at)
                w, size = self.m.half(at), 2
                target = self.call(at, True)
                pool = self.literal(at, True)
                stop = False
                if target is not None:
                    references[at], size = target, 4
                elif pool is not None:
                    if self.inside(pool):
                        end = max(end, pool + 4)
                        references[at] = self.m.word(pool)
                elif w >> 11 == 0x1C:  # B
                    offset = (w & 0x7FF) << 1
                    work.append(at + 4 + offset - ((offset & 0x800) << 1))
                    stop = True
                elif w >> 12 == 13 and w >> 8 & 15 < 14:  # B<cond>
                    offset = (w & 0xFF) << 1
                    work.append(at + 4 + offset - ((offset & 0x100) << 1))
                elif w & 0xFF87 == 0x4487:  # ADD PC, Rn: a switch over halfword offsets
                    count, back = None, at - 2
                    while count is None and back > at - 0x20:
                        b = self.m.half(back)
                        if b >> 11 == 5:
                            count = b & 0xFF
                        back -= 2
                    if count is not None:
                        table = at + 2
                        for i in range(count + 1):
                            step = struct.unpack("<h", struct.pack("<H", self.m.half(table + 2 * i)))[0]
                            work.append(at + 4 + step)
                        end = max(end, table + 2 * (count + 1))
                    stop = True
                elif w & 0xFF00 == 0xBD00 or w & 0xFF07 == 0x4700 or w & 0xFF87 == 0x4687:  # POP {PC}, BX, MOV PC
                    stop = True
                end = max(end, at + size)
                if stop:
                    break
                at += size
        return end, references, sorted(seen)


class Map:
    """The addresses found so far, by module, with where each came from and what disagreed."""

    def __init__(self, modules):
        self.modules = {m.name: m for m in modules}
        self.code = {m.name: Code(m) for m in modules}
        self.order = link_order()
        self.home = {o: name for name, objects in self.order.items() for o in objects}
        self.found = {name: {} for name in self.modules}  # name -> address (bit 0: Thumb function)
        self.origin = {}
        self.assembly = collections.defaultdict(list)  # .s object -> [(address, name)]
        self.shared = set()  # names several files give to something of their own
        self.conflicts = []
        self.warnings = []

    def module_at(self, address, module):
        """The module that holds `address` seen from `module`: itself, the static one, or None."""
        for name in (module, "arm9"):
            m = self.modules[name]
            if m.base <= address < m.end + m.bss:
                return name
        return "arm9"  # the ITCM, the DTCM, or an overlay seen from the static module

    def add(self, module, name, address, origin):
        """Record that `name`, seen from `module`, is at `address`."""
        home = self.module_at(address & ~1, module) or module
        known = self.found[home].get(name)
        if known is None:
            self.found[home][name] = address
            self.origin[home, name] = origin
        elif known & ~1 != address & ~1:
            self.conflicts.append((home, name, known, address, self.origin[home, name], origin))
        elif address & 1:
            self.found[home][name] = address

    def key(self, target, name, local=True):
        """The map's name for `name` as the file `target` uses it.

        A static of a name that several files have is told apart by its file, and so is one inside a function.
        """
        return target + "|" + name if local and (name in self.shared or re.search(r"\.\d+$", name)) else name

    def find_shared(self, objects):
        """Learn which names more than one of the objects ({target: Elf}) give to a static of its own."""
        count = collections.Counter()
        for e in objects.values():
            count.update({s.name for s in e.symbols if s.bind == elf.STB_LOCAL and s.kind in (elf.STT_FUNC, elf.STT_OBJECT)
                          and 0 < s.section < 0xFF00})
        self.shared = {name for name, n in count.items() if n > 1}

    def get(self, module, name):
        """The address of `name` seen from `module`, or None."""
        for home in (module, "arm9"):
            if name in self.found[home]:
                return self.found[home][name]
        return None


def strip(line):
    """An assembly line without its comment."""
    return re.split(r"//|;|@(?=\s)", line, maxsplit=1)[0].strip()


def item_size(line, thumb):
    """Bytes a line of assembly takes, or None when it depends on where it is."""
    if m := DATA.match(line):
        kind, values = m[1], m[2]
        if kind in ("word", "long"):
            return 4 * (values.count(",") + 1)
        if kind in ("hword", "short"):
            return 2 * (values.count(",") + 1)
        if kind == "byte":
            return values.count(",") + 1
        if kind in ("space", "skip"):
            return int(values.split(",")[0], 0)
        return None
    if line.startswith("."):
        return 0
    return 4 if not thumb or CALL.match(line) else 2


def assembly_blocks(found):
    """The functions written in assembly: (object, name, thumb, stated address or None, lines)."""
    for path, _, files in [w for top in ("asm", "lib") for w in os.walk(top)]:
        path = path.replace("\\", "/")
        if "ARM7" in path or "syscall" in path or "/macros" in path:
            continue
        for file in sorted(files):
            if file.endswith(".s"):
                yield from assembly_file(path + "/" + file, found)
    for source in build.sources():
        yield from inline_assembly(source)


def assembly_file(path, found):
    """The functions of one .s file; its labels with an address go to `found`."""
    target, name, thumb, address, lines = path[:-2], None, False, None, []
    for raw in open(path, encoding="utf-8", errors="replace"):
        if m := START.match(raw):
            if name:
                yield target, name, thumb, address, lines
            name, thumb, address, lines = m[3], m[2] == "thumb", None, []
            continue
        if re.match(r"\s*(arm|thumb)_func_end", raw) or re.match(r"\s*\.(data|rodata|bss|section)\b", raw):
            if name:
                yield target, name, thumb, address, lines
            name = None
            continue
        if m := LABEL.match(raw):
            if m[2]:
                found.append((target, m[1], int(m[2], 16) | (1 if m[1] == name and thumb else 0)))
            if m[1] == name:
                address = int(m[2], 16) if m[2] else None
            elif name:
                lines.append(m[1] + ":")
            raw = raw[m.end():]
        line = strip(raw)
        if name and line:
            lines.append(line)
    if name:
        yield target, name, thumb, address, lines


def inline_assembly(source):
    """The assembly bodies of the functions of a C file that don't match."""
    text = build.read(source)
    target = source.rsplit(".", 1)[0]
    thumb = False
    lines, body, name = text.split("\n"), None, None
    for raw in lines:
        if re.match(r"#pragma\s+thumb\s+on|#include\s*<nitro/code16", raw):
            thumb = True
        elif re.match(r"#pragma\s+thumb\s+(off|reset)|#include\s*<nitro/code32", raw):
            thumb = False
        if m := NONMATCH.match(raw):
            name = re.sub(r"\(.*", "", m[1]).split()[-1].lstrip("*&")
            body = None
        elif name and re.match(r"#else", raw):
            body = []
        elif name and re.match(r"#endif|\}", raw):
            if body:
                yield target, name, thumb, None, body
            name = None
        elif name and body is not None:
            if m := LABEL.match(raw):
                body.append(m[1] + ":")
                raw = raw[m.end():]
            if line := strip(raw):
                body.append(line)


def place(lines, thumb, address):
    """The start of a function from the first label that names its address; None when there is none."""
    if address is not None:
        return address
    at = 0
    for line in lines:
        if line.endswith(":"):
            if m := ADDRESS_LABEL.match(line[:-1]):
                return int(m[1], 16) - at
            continue
        size = item_size(line, thumb)
        if size is None:
            return None
        at += size
    return None


def read_assembly(table):
    """Steps 1 and 2: the labels' own addresses and what the instructions name."""
    stated, blocks = [], []
    for block in assembly_blocks(stated):
        blocks.append(block)
    if os.path.exists(PLACES):  # the functions written in C since, with what their assembly file said
        for line in open(PLACES, encoding="utf-8"):
            if not line.strip():  # a merge of two branches can leave one
                continue
            module, address, source, name = line.split()
            table.add(module, table.key(source.rsplit(".", 1)[0], name), int(address, 16), "places")
    for target, name, address in stated:
        if (module := table.home.get(target)) is not None:
            table.add(module, name, address, "label " + target)
    placed = 0
    for target, name, thumb, address, lines in blocks:
        module = table.home.get(target)
        in_c = target.startswith("src/")
        name = table.key(target, name, in_c)
        if module is None:
            table.warnings.append("%s is not in arm9.lsf" % target)
            continue
        start = place(lines, thumb, address)
        if start is None:
            continue
        placed += 1
        table.add(module, name, start | thumb, "assembly " + target)
        if target.startswith(("asm/", "lib/")):
            table.assembly[target].append((start, name))
        code, at = table.code[module], start
        for line in lines:
            if line.endswith(":"):
                if m := ADDRESS_LABEL.match(line[:-1]):
                    if at != int(m[1], 16) and at is not None:
                        if abs(at - int(m[1], 16)) > 3:
                            table.warnings.append("%s: %s reached at %08X" % (name, line, at))
                    at = int(m[1], 16)
                continue
            if at is None:
                continue
            if m := CALL.match(line):
                target_address = code.call(at, thumb)
                if target_address is None:
                    table.warnings.append("%s: no call at %08X (%s)" % (name, at, line))
                elif not ADDRESS_LABEL.match(m[2]):
                    table.add(module, table.key(target, m[2], in_c), target_address, "call in " + name)
            elif m := LITERAL.match(line):
                pool = code.literal(at, thumb)
                if pool is not None and code.inside(pool):
                    table.add(module, table.key(target, m[1], in_c), table.modules[module].word(pool) - number(m[2]), "literal in " + name)
            elif (m := DATA.match(line)) and m[1] in ("word", "long"):
                for i, value in enumerate(m[2].split(",")):
                    if (n := NAME.match(value.strip())) and not ADDRESS_LABEL.match(n[1]) and code.inside(at + 4 * i):
                        table.add(module, table.key(target, n[1], in_c), table.modules[module].word(at + 4 * i) - number(n[2]), "literal in " + name)
            size = item_size(line, thumb)
            at = None if size is None else at + size
    return len(blocks), placed


class Function:
    """A function the C defines: its name, its object and what its compiled code refers to."""

    def __init__(self, target, name, references, weak, uses=()):
        self.target, self.name, self.references, self.weak = target, name, references, weak
        self.uses = uses  # [(name, addend, whether it is called)]
        self.strings = set()  # the text of the string literals it uses


# libgcc's helpers, which the ROM has none of (check.py's HELPERS).
HELPER = re.compile(r"^__(?:aeabi_\w+|\w+[sd][if]\d?)$")


def variable_name(symbol, e):
    """The name a relocation's symbol stands for: its own, or that of the variable whose section it is.

    A static variable inside a function has a number after its name, which only GCC knows.
    """
    name = symbol.name
    if symbol.kind == elf.STT_SECTION:
        m = re.match(r"\.(?:text|bss|data|rodata|data\.rel\.ro|data\.rel)(?:\.local)?\.([A-Za-z_][\w.]*)$", e.sections[symbol.section].name)
        name = m[1] if m and not re.search(r"\.str\d", "." + m[1]) else ""
        if name in e.function_names and not e.sections[symbol.section].name.startswith(".text"):
            name = ""  # the table of a switch, in a section named after its function
    return name


# The relocations of a call or a branch to a function (ARM IHI 0044: CALL, JUMP24, PC24, THM_CALL).
CALL_RELOCATIONS = (28, 29, 1, 10)

def symbol_key(table, target, symbol, e):
    """The map's name for what a relocation's symbol stands for, or "" for a string or nothing."""
    return table.key(target, variable_name(symbol, e), symbol.bind == elf.STB_LOCAL)


def compiled_functions(table, target, source):
    """The functions of one compiled C file, in source order, with the names each refers to."""
    e = elf.Elf(build.object_of(source))
    result = []
    for f in e.functions():
        names = [symbol_key(table, target, r[2], e) for r in e.sections[f.section].relocations if r[2].name and r[2].kind != elf.STT_SECTION]
        if "D2" in f.name or "C2" in f.name and any(o.section == f.section for o in result[-1:]):
            continue
        uses, strings = [], set()
        code = e.sections[f.section]
        for where, kind, symbol, _ in code.relocations:
            if name := symbol_key(table, target, symbol, e):
                call = kind in CALL_RELOCATIONS
                uses.append((name, 0 if call else struct.unpack_from("<i", code.data, where)[0], call))
            elif symbol.kind == elf.STT_SECTION and re.search(r"\.str\d", e.sections[symbol.section].name):
                text = e.sections[symbol.section].data[struct.unpack_from("<I", code.data, where)[0]:]
                strings.add(text[:text.find(b"\0") + 1])
        result.append(Function(target, table.key(target, f.name, f.bind == elf.STB_LOCAL), names, f.bind == elf.STB_WEAK, uses))
        result[-1].section = f.section
        result[-1].strings = strings
    return result


def sequence(table, module, verbose):
    """Step 3: give the C functions of a module the functions its code shows, between known ones."""
    code, wanted = table.code[module], []
    # Without the letters' case: arm9.lsf and the file names disagree on flipBoard.
    sources = {s.rsplit(".", 1)[0].lower(): s for s in build.sources()}
    for target in table.order[module]:
        if target.lower() in sources:
            wanted += compiled_functions(table, target, sources[target.lower()])
        elif target in table.assembly:
            wanted += [Function(target, name, [], False) for _, name in sorted(table.assembly[target])]
    anchors = [(i, table.found[module][f.name]) for i, f in enumerate(wanted) if f.name in table.found[module]]
    # Keep the longest run of anchors whose addresses rise in link order.
    best, back = [], []
    for k, (i, address) in enumerate(anchors):
        at = bisect.bisect_left([a for a, _ in best], address & ~1)
        back.append(best[at - 1][1] if at else None)
        best[at:at + 1] = [(address & ~1, k)]
    kept, k = [], best[-1][1] if best else None
    while k is not None:
        kept.append(anchors[k])
        k = back[k]
    kept.reverse()
    ends(table, module, wanted, kept)
    result = {"wanted": len(wanted), "anchors": len(anchors), "in order": len(kept), "placed": 0, "gaps": []}
    known_calls = {a & ~1 for a in table.found[module].values()}
    for (i, first), (j, last) in zip(kept, kept[1:]):
        if j == i + 1:
            continue
        between = []
        address, thumb = first & ~1, first & 1
        if not wanted[i].name:  # the module's start: the code there is a function to place
            address, thumb = first & 0x7FFFFFFE, first >> 31
            between.append(address | thumb)
        while True:
            end = code.walk(address, thumb)[0]
            address = end + 3 & ~3
            while address < last & ~1 and table.modules[module].word(address) == 0:
                address += 4
            if address >= last & ~1:
                break
            thumb = guess_thumb(table, module, address, thumb)
            between.append(address | thumb)
        names = wanted[i + 1:j]
        if address != last & ~1:
            result["gaps"].append((wanted[i].name, wanted[j].name, len(names), "ran past"))
            continue
        chosen = align(table, module, names, between)
        if chosen is None:
            result["gaps"].append((wanted[i].name, wanted[j].name, len(names), len(between)))
            continue
        for f, where in chosen:
            table.add(module, f.name, where, "order " + f.target)
            result["placed"] += 1
    return result


def ends(table, module, wanted, kept):
    """Add to `kept` what bounds a module's functions: where its first one starts and its code stops."""
    m, code = table.modules[module], table.code[module]
    if module == "arm9":  # the entry point jumps to NitroMain, the first function of main.o
        first = next((v for v in code.walk(m.entry, 0)[1].values() if m.entry < v < kept[0][1]
                      and code.inside(v & ~1) and m.word(v & ~1) >> 16 == 0xE92D), None)
    else:
        first = m.base
    if first is not None and kept[0][0] > 0:
        wanted.insert(0, Function("", "", [], False))
        kept[:] = [(i + 1, a) for i, a in kept]
        kept.insert(0, (0, None))
        kept[0] = (0, first | guess_thumb(table, module, first & ~1, 0) << 31)
    last, thumb = kept[-1][1] & ~1, kept[-1][1] & 1
    if kept[-1][0] < len(wanted) - 1:
        data = min((a for a in table.found[module].values() if a & ~1 > last), default=m.end)
        address = last
        for _ in range(3 * (len(wanted) - kept[-1][0])):
            following = code.walk(address, thumb)[0] + 3 & ~3
            while following < min(m.end, data) and m.word(following) == 0:
                following += 4
            if following >= min(m.end, data) or not starts_function(m, following):
                break
            address, thumb = following, guess_thumb(table, module, following, thumb)
        wanted.append(Function("", "", [], False))
        kept.append((len(wanted) - 1, code.walk(address, thumb)[0] + 3 & ~3))


def starts_function(m, address):
    """Whether the words at `address` read as the start of ARM or Thumb code and not as data."""
    w = m.word(address)
    if w >> 28 == 14 and w >> 25 & 7 != 7:
        return True
    return w >> 8 & 0xFE == 0xB4 or w & 0xF800 in (0x4800, 0x2000) or w >> 16 == 0x4770


def guess_thumb(table, module, address, before):
    """Whether the function at `address` is Thumb: an ARM one starts with instructions of condition AL."""
    m = table.modules[module]
    arm = sum(m.word(address + 4 * i) >> 28 == 14 for i in range(4) if address + 4 * i + 4 <= m.end)
    return 0 if arm >= 3 else 1 if arm == 0 else before


def likeness(table, module, f, address):
    """How well the names a C function refers to agree with what the code at `address` refers to."""
    references = table.code[module].walk(address & ~1, address & 1)[1]
    actual = collections.Counter(v & ~1 for v in references.values())
    expected = [table.get(module, n) for n in set(f.references)]
    known = [e & ~1 for e in expected if e is not None]
    if not known:
        return 0.5 if not actual else 0.3
    hit = sum(1 for e in known if e in actual)
    return hit / len(known)


# What pairing a C function with some code is worth: the likeness of their calls over this much. Below it,
# leaving both without a partner is better.
LIKENESS_NEEDED = 0.45


def align(table, module, names, addresses):
    """Pair C functions with code in order; None when there is too much of both to compare.

    The linker drops functions nothing refers to and a table can be mistaken for code, so either side may
    have more; which ones pair is what makes their references agree best.
    """
    if len(names) == len(addresses):
        return list(zip(names, addresses))
    rows, columns = len(names), len(addresses)
    if rows * columns > 90000:
        return None
    like = [[likeness(table, module, f, a) - LIKENESS_NEEDED for a in addresses] for f in names]
    score = [[0.0] * (columns + 1) for _ in range(rows + 1)]
    for i in range(1, rows + 1):
        for j in range(1, columns + 1):
            score[i][j] = max(score[i - 1][j], score[i][j - 1], score[i - 1][j - 1] + like[i - 1][j - 1])
    pairs, i, j = [], rows, columns
    while i and j:
        if score[i][j] == score[i - 1][j]:
            i -= 1
        elif score[i][j] == score[i][j - 1]:
            j -= 1
        else:
            pairs.append((names[i - 1], addresses[j - 1]))
            i, j = i - 1, j - 1
    return pairs[::-1]


def eliminate(table, functions):
    """Step 4, one round: name what is left over on both sides of each C function; how many were found."""
    named = {m: {a & ~1 for a in names.values()} for m, names in table.found.items()}
    votes = collections.defaultdict(collections.Counter)

    def look(item):
        module, f, address = item
        references = table.code[module].walk(address & ~1, address & 1)[1]
        everything = list(references.items())
        m, result = table.modules[module], []
        for calls in (True, False):
            mine = collections.Counter((n, a) for n, a, c in f.uses if c == calls and table.get(module, n) is None
                                       and not HELPER.match(n) and n != f.name)
            theirs = collections.Counter()
            for at, value in everything:
                is_call = table.code[module].call(at, address & 1) is not None
                if not is_call and any(m.base <= value < m.end and m.data.startswith(t, value - m.base) for t in f.strings):
                    continue
                home = table.module_at(value & ~1, module)
                if is_call == calls and home and value & ~1 not in named[home] and value & ~1 not in named["arm9"] \
                        and not m.base <= value - 0 < 0x02000800:
                    theirs[value] += 1
            if len(mine) == 1 and len(theirs) == 1:
                result.append((next(iter(mine)), next(iter(theirs)), 1.0))
            elif len(mine) == len(theirs) and calls:
                for (key, count) in mine.items():  # told apart by how often each is called
                    same = [v for v, c in theirs.items() if c == count]
                    if len(same) == 1 and list(mine.values()).count(count) == 1:
                        result.append((key, same[0], 0.7))
                if len(set(mine.values())) == 1:   # or by the order they are first called in
                    for key, value in zip(mine, theirs):
                        result.append((key, value, 0.4))
        return module, result

    with ThreadPoolExecutor(build.WORKERS) as pool:
        for module, result in pool.map(look, functions):
            for (name, addend), value, weight in result:
                home = table.module_at(value - addend & ~1, module) or module
                votes[home, name][value - addend] += weight
    added = 0
    for (home, name), counter in sorted(votes.items()):
        (value, weight), *others = counter.most_common(2)
        if weight >= 0.8 and (not others or others[0][1] * 3 <= weight) and table.get(home, name) is None:
            table.add(home, name, value, "elimination, weight %.1f" % weight)
            added += 1
    return added


def main():
    verbose = "-v" in sys.argv
    table = Map(rom.load(sys.argv[1]))
    with ThreadPoolExecutor(build.WORKERS) as pool:
        table.find_shared(dict(pool.map(lambda s: (s, elf.Elf(build.object_of(s))), build.sources())))
    blocks, placed = read_assembly(table)
    print("assembly: %d functions, %d placed; %d names" % (blocks, placed, sum(map(len, table.found.values()))))
    for module in table.order:
        for turn in range(3):
            r = sequence(table, module, verbose)
            if not r["placed"]:
                break
        print("%-10s %5d functions, %5d known before, %5d in order, %d placed last, %d gaps left (%d functions)" % (
            module, r["wanted"], r["anchors"], r["in order"], r["placed"], len(r["gaps"]), sum(g[2] for g in r["gaps"])))
        for gap in r["gaps"][:40 if verbose else 0]:
            print("    ", gap)
    sources = {s.rsplit(".", 1)[0].lower(): s for s in build.sources()}
    functions = []
    for module, targets in table.order.items():
        for target in targets:
            if target.lower() in sources:
                functions += [(module, f, table.found[module][f.name]) for f in compiled_functions(table, target, sources[target.lower()])
                              if f.name in table.found[module]]
    rounds = []
    while len(rounds) < 12 and (count := eliminate(table, functions)):
        rounds.append(count)
    left = {(m, n) for m, f, _ in functions for n, _, _ in f.uses if table.get(m, n) is None and not HELPER.match(n)}
    print("elimination: %s names found; %d still without an address" % (rounds, len({n for _, n in left})))
    if verbose:
        print("   ", sorted({n for _, n in left})[:80])
    print("%d conflicts, %d warnings" % (len(table.conflicts), len(table.warnings)))
    if verbose:
        for c in table.conflicts[:60]:
            print("   %s %s: %08X and %08X (%s; %s)" % c)
        for w in table.warnings[:40]:
            print("  ", w)
    os.makedirs(os.path.dirname(OUTPUT), exist_ok=True)
    with open(OUTPUT, "w", encoding="utf-8", newline="\n") as out:
        json.dump({"modules": {n: {k: v for k, v in sorted(names.items())} for n, names in table.found.items()},
                   "shared": sorted(table.shared),
                   "origin": {m + ":" + n: o for (m, n), o in sorted(table.origin.items())}}, out, indent=0)


if __name__ == "__main__":
    main()
