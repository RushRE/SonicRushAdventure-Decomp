"""Sonic Rush Adventure equivalence check: writes in C, from the ROM, the data a file only declares.

    py tools/equiv/romtoc.py src/x.c ... [NAME=COUNT ...] [-NAME ...]

COUNT is the elements of an array whose end can't be told; a -NAME is left alone.

A declaration at the start of a line, "extern T name[..];" or "NOT_DECOMPILED T name[..];", of a variable no C defines
gets its definition under NON_MATCHING, with the type of the object's debug information and the ROM's values. What a
pointer points at gets an array of its own before it, which ends where the next known datum starts. The file has to be
compiled and the map of addresses made; data.py checks the result.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import re
import sys

import check
import compile as build
import dwarf
import elf

TAG_VARIABLE, TAG_MEMBER, AT_MEMBER_LOCATION, AT_BIT_SIZE = 0x34, 0x0D, 0x38, 0x0D
LINE = 150
DECLARATION = re.compile(r"^(?:extern|NOT_DECOMPILED) ([^;()]*?(?:\(\*[^;]*)?;)[ \t]*(?://.*)?$", re.M)


class Writer:
    def __init__(self, project, module, source):
        self.project, self.module, self.source = project, module, source
        self.text_of_file = build.read(source)
        self.elf = elf.Elf(build.object_of(source))
        self.dies = dwarf.read(self.elf)
        self.types = {}
        for die in self.dies.values():
            if die.tag == TAG_VARIABLE and dwarf.AT_NAME in die.attributes and dwarf.AT_TYPE in die.attributes:
                self.types.setdefault(die.attributes[dwarf.AT_NAME], die.attributes[dwarf.AT_TYPE])
        self.modules = {m.name: m for m in project.modules}
        self.names = {}
        for owner in (module, "arm9"):
            for name, address in project.table.found[owner].items():
                if "|" not in name:
                    self.names.setdefault(address, name)
        self.edges, self.targets = set(), {}

    def memory(self, address):
        owner = self.modules.get(self.project.table.module_at(address, self.module) or "")
        return owner if owner and owner.base <= address < owner.base + len(owner.data) else None

    def number(self, address, size):
        owner = self.memory(address)
        return int.from_bytes(owner.data[address - owner.base:address - owner.base + size], "little")

    def text(self, address):
        owner = self.memory(address)
        raw = owner.data[address - owner.base:]
        return '"%s"' % raw[:raw.index(b"\0")].decode("ascii").replace("\\", "\\\\").replace('"', '\\"').replace("\n", "\\n")

    def size(self, kind):
        return dwarf.size_of(self.dies, kind) or 4

    def next_edge(self, address):
        return min(e for e in self.edges if e > address)

    def value(self, address, kind, path):
        """The C of what is at `address`: a string, or a list for something in braces."""
        typedef = self.dies[kind]
        while typedef.tag in (dwarf.TAG_CONST, dwarf.TAG_VOLATILE):
            typedef = self.dies[typedef.attributes[dwarf.AT_TYPE]]
        named = typedef.attributes.get(dwarf.AT_NAME) if typedef.tag == dwarf.TAG_TYPEDEF else None
        die, _ = dwarf.strip(self.dies, kind)
        if die.tag == dwarf.TAG_ARRAY:
            inner = die.attributes[dwarf.AT_TYPE]
            counts = [c.attributes.get(dwarf.AT_COUNT, c.attributes.get(dwarf.AT_UPPER, -1) + 1) for c in die.children if c.tag == dwarf.TAG_SUBRANGE]
            return self.array(address, inner, counts, path)
        if die.tag in (dwarf.TAG_STRUCT, dwarf.TAG_CLASS):
            return [self.value(address + (m.attributes.get(AT_MEMBER_LOCATION) or 0), m.attributes[dwarf.AT_TYPE], path + [m.attributes.get(dwarf.AT_NAME, "")])
                    for m in die.children if m.tag == TAG_MEMBER]
        if die.tag == dwarf.TAG_UNION:
            m = next(m for m in die.children if m.tag == TAG_MEMBER)
            return [self.value(address, m.attributes[dwarf.AT_TYPE], path)]
        size = self.size(kind)
        n = self.number(address, size)
        if die.tag == dwarf.TAG_POINTER:
            return self.pointer(n, die.attributes.get(dwarf.AT_TYPE), path)
        if die.attributes.get(dwarf.AT_ENCODING) in dwarf.SIGNED and n >> 8 * size - 1:
            n -= 1 << 8 * size
        if named in ("fx32", "fx16"):
            short = repr(n / 4096)
            if len(short) <= 8 and "e" not in short:
                return "FLOAT_TO_%s(%s)" % (named.upper(), short)
        return str(n) if abs(n) < 4096 else ("-0x%X" % -n if n < 0 else "0x%X" % n)

    def pointer(self, n, pointed, path):
        if not n:
            return "NULL"
        die = dwarf.strip(self.dies, pointed)[0] if pointed is not None else None
        if die and die.tag == dwarf.TAG_ROUTINE:
            return self.names.get(n, self.names.get(n & ~1, "unknown_%08X" % n))
        if die and die.tag == dwarf.TAG_BASE and die.attributes.get(dwarf.AT_NAME) == "char":
            return self.text(n)
        self.edges.add(n)
        if n not in self.targets:
            known = self.names.get(n, "")
            self.targets[n] = (known if re.search(r"\b%s\b" % re.escape(known or "-"), self.text_of_file) else "_".join(str(p) for p in path if p != ""), pointed)
        return self.targets[n][0]

    def array(self, address, inner, counts, path):
        size = self.size(inner)
        for c in counts[1:]:
            size *= c
        count = counts[0] or COUNTS.get("_".join(map(str, path))) or (self.next_edge(address) - address) // size
        die, _ = dwarf.strip(self.dies, inner)
        if len(counts) == 1 and die.tag == dwarf.TAG_BASE and die.attributes.get(dwarf.AT_NAME) == "char":
            return self.text(address)
        if len(counts) > 1:
            return [self.array(address + i * size, inner, counts[1:], path + [i]) for i in range(count)]
        return [self.value(address + i * size, inner, path + [i]) for i in range(count)]


def written(value, indent=0):
    if isinstance(value, str):
        return value
    parts = [written(v, indent + 4) for v in value]
    line = "{ " + ", ".join(parts) + " }"
    if len(line) + indent <= LINE and "\n" not in line and not (indent == 0 and len(value) > 3 and any(isinstance(v, list) for v in value)):
        return line
    rows, row = [], ""
    for v, p in zip(value, parts):
        if row and (isinstance(v, list) or len(row) + len(p) + indent > LINE):
            rows.append(row.rstrip())
            row = ""
        row += p + ", "
    rows.append(row.rstrip())
    pad = " " * (indent + 4)
    return "{\n" + "\n".join(pad + r for r in rows) + "\n" + " " * indent + "}"


def type_name(dies, offset):
    """A type's name in C, for the arrays this writes."""
    if offset is None:
        return "u32"
    die = dies[offset]
    a = die.attributes
    if die.tag == dwarf.TAG_CONST:
        return type_name(dies, a.get(dwarf.AT_TYPE)) + ("const" if dwarf.strip(dies, a.get(dwarf.AT_TYPE))[0] and dies[a[dwarf.AT_TYPE]].tag == dwarf.TAG_POINTER else "")
    if die.tag == dwarf.TAG_POINTER:
        inner = a.get(dwarf.AT_TYPE)
        if inner is None:
            return "void *"
        return ("const " if dies[inner].tag == dwarf.TAG_CONST and dwarf.strip(dies, inner)[0] and dwarf.strip(dies, inner)[0].tag != dwarf.TAG_POINTER else "") + type_name(dies, inner) + " *"
    prefix = {dwarf.TAG_STRUCT: "struct ", dwarf.TAG_UNION: "union "}.get(die.tag, "")
    return prefix + a[dwarf.AT_NAME]


def convert(project, module, source):
    raw = open(source, encoding="utf-8", newline="").read()
    text = raw.replace("\r\n", "\n")
    w = Writer(project, module, source)
    found = []
    for m in DECLARATION.finditer(text):
        name = next((n for n in re.findall(r"[A-Za-z_]\w*", re.sub(r"\[[^\]]*\]", "", m[1]))[::-1] if n in w.types), None)
        address = name and project.table.get(module, name)
        if address is None or name in DEFINED or "-" + name in sys.argv:
            continue
        found.append((m, name, address))
    w.edges |= {a for _, _, a in found} | {m.base + len(m.data) for m in project.modules} | EDGES.get(module, set())
    for again in range(4):  # what is pointed at also ends what comes before it
        before = len(w.edges)
        for _, name, address in found:
            if w.memory(address):
                w.value(address, w.types[name], [name])
        for address, (name, kind) in list(w.targets.items()):
            follow(w, address, name, kind)
        if len(w.edges) == before:
            break
    out, last, done = [], 0, set()
    for m, name, address in found:
        lines = []
        if w.memory(address) is None:
            lines.append(m[1])
        else:
            value = written(w.value(address, w.types[name], [name]))
            emit(w, value, done, lines)
            lines.append(m[1][:-1] + " = " + value + ";")
        out += [text[last:m.start()], "#ifdef NON_MATCHING\n", "\n".join(lines), "\n#else\n", m[0], "\n#endif"]
        last = m.end()
        DEFINED.add(name)
    new = "".join(out) + text[last:]
    while (again := merge(new)) != new:
        new = again
    open(source, "w", encoding="utf-8", newline="").write(new.replace("\n", "\r\n") if "\r\n" in raw else new)
    print(source, len(found), "variables,", len(done), "arrays they point at")


BLOCK = r"#ifdef NON_MATCHING\n((?:(?!#).*\n)+)#else\n((?:(?:extern|NOT_DECOMPILED) .*\n)+)#endif\n"


def merge(text):
    """Two definitions one after the other share their #ifdef."""
    return re.sub(BLOCK + BLOCK, lambda m: "#ifdef NON_MATCHING\n%s%s#else\n%s%s#endif\n" % (m[1], m[3], m[2], m[4]), text, count=1)


def follow(w, address, name, kind):
    count = COUNTS.get(name) or (w.next_edge(address) - address) // w.size(kind) if kind is not None else COUNTS.get(name) or (w.next_edge(address) - address) // 4
    if kind is None:
        return ["0x%X" % n if n >= 4096 else str(n) for n in (w.number(address + 4 * i, 4) for i in range(count))]
    if dwarf.strip(w.dies, kind)[0] is None:
        return follow(w, address, name, None)
    return [w.value(address + i * w.size(kind), kind, [name, i]) for i in range(max(count, 1))]


def emit(w, value, done, lines):
    for address, (name, kind) in list(w.targets.items()):
        if name in done or not re.search(r"\b%s\b" % re.escape(name), value) or w.memory(address) is None:
            continue
        done.add(name)
        inner = written(follow(w, address, name, kind))
        emit(w, inner, done, lines)
        real = kind if kind is not None and dwarf.strip(w.dies, kind)[0] is not None else None
        kind_name = type_name(w.dies, real)
        if not kind_name.endswith("*const") and (kind is None or w.dies[kind].tag == dwarf.TAG_CONST):
            kind_name = "const " + kind_name
        own = "" if re.search(r"^(?:extern|NOT_DECOMPILED) .*\b%s\b" % re.escape(name), w.text_of_file, re.M) else "static "
        lines.append("%s%s%s[] = %s;" % (own, (kind_name + " ").replace("* ", "*"), name, inner))


DEFINED, EDGES = set(), {}
COUNTS = {a.split("=")[0]: int(a.split("=")[1]) for a in sys.argv[1:] if "=" in a}


def main():
    project = check.prepare()
    for module, source in project.targets:
        for s in elf.Elf(build.object_of(source)).symbols:
            if s.section and s.name:
                DEFINED.add(s.name)
    for module, source in project.targets:
        if source in sys.argv[1:]:
            # a label with only its address for a name may be the middle of something
            EDGES[module] = {a & ~1 for owner in (module, "arm9") for n, a in project.table.found[owner].items() if not re.search(r"(^|\|)_0\w{7}$", n)}
    for module, source in project.targets:
        if source in sys.argv[1:]:
            convert(project, module, source)


if __name__ == "__main__":
    main()
