"""Sonic Rush Adventure equivalence check: the little of ELF that the check reads.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import struct

SHT_SYMTAB, SHT_RELA, SHT_NOBITS, SHT_REL = 2, 4, 8, 9
STT_OBJECT, STT_FUNC, STT_SECTION = 1, 2, 3
STB_LOCAL, STB_WEAK = 0, 2


class Symbol:
    __slots__ = ("name", "value", "size", "bind", "kind", "section")

    def __init__(self, name, value, size, info, section):
        self.name, self.value, self.size, self.section = name, value, size, section
        self.bind, self.kind = info >> 4, info & 15


class Section:
    __slots__ = ("index", "name", "kind", "flags", "address", "data", "size", "link", "info", "relocations", "align")


class Elf:
    """An object or executable: `sections`, `symbols` and each section's relocations.

    A relocation is (offset, type, symbol, addend); the addend is None when it sits in the code.
    """

    def __init__(self, path):
        blob = open(path, "rb").read()
        if blob[:4] != b"\x7fELF":
            raise ValueError("%s is not an ELF file" % path)
        offset = struct.unpack_from("<I", blob, 32)[0]
        size, count, names = struct.unpack_from("<3H", blob, 46)
        self.sections, self.symbols = [], []
        raw = [struct.unpack_from("<10I", blob, offset + i * size) for i in range(count)]
        text = blob[raw[names][4]:raw[names][4] + raw[names][5]]
        for i, r in enumerate(raw):
            s = Section()
            s.index, s.kind, s.flags, s.address, s.size, s.link, s.info, s.align = i, r[1], r[2], r[3], r[5], r[6], r[7], r[8]
            s.name = text[r[0]:text.index(b"\0", r[0])].decode()
            s.data = b"" if s.kind == SHT_NOBITS else blob[r[4]:r[4] + r[5]]
            s.relocations = []
            self.sections.append(s)
        for s in self.sections:
            if s.kind == SHT_SYMTAB:
                strings = self.sections[s.link].data
                for at in range(0, len(s.data), 16):
                    name, value, length, info, _, section = struct.unpack_from("<3I2BH", s.data, at)
                    self.symbols.append(Symbol(strings[name:strings.index(b"\0", name)].decode(), value, length, info, section))
        for s in self.sections:
            if s.kind in (SHT_REL, SHT_RELA):
                target, step = self.sections[s.info], 12 if s.kind == SHT_RELA else 8
                for at in range(0, len(s.data), step):
                    where, info = struct.unpack_from("<2I", s.data, at)
                    addend = struct.unpack_from("<i", s.data, at + 8)[0] if step == 12 else None
                    target.relocations.append((where, info & 0xFF, self.symbols[info >> 8], addend))
                target.relocations.sort(key=lambda r: r[0])
        self.function_names = {s.name for s in self.symbols if s.kind == STT_FUNC}

    def section(self, name):
        return next((s for s in self.sections if s.name == name), None)

    def functions(self):
        """The functions defined here, in the order of their sections, which is the source's."""
        found = [s for s in self.symbols if s.kind == STT_FUNC and 0 < s.section < 0xFF00]
        return sorted(found, key=lambda s: (s.section, s.value & ~1))
