"""Sonic Rush Adventure equivalence check: the code modules of the ROM.

Reads the ARM9 static module and its overlays out of the cartridge image and undoes their
compression, so the check runs the original's own instructions. Nothing it reads is ever
written inside the repository except below build/, which git ignores.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import hashlib
import os
import struct
import sys

# Offsets of the cartridge header (GBATEK, "DS Cartridge Header").
HEADER_ARM9_OFFSET = 0x20
HEADER_OVERLAY_TABLE = 0x50
HEADER_FAT_OFFSET = 0x48
# One entry of the ARM9 overlay table: id, address, size, bss size, ctor start, ctor end, file, flags.
OVERLAY_ENTRY = struct.Struct("<8I")
OVERLAY_COMPRESSED = 1 << 24
# The names the decompilation gives the overlays, in the order of arm9.lsf.
OVERLAY_NAMES = ["ZoneAct", "Boss1", "Boss2", "Menus1", "Menus2", "Hub", "Sail", "Cutscene",
                 "DWCUtility", "ExBoss"]
# The two words that close the module parameters block of the SDK's crt0 (0xDEC00621, 0x2106C0DE).
MODULE_PARAMS_MAGIC = struct.pack("<2I", 0xDEC00621, 0x2106C0DE)


class Module:
    """One code module as it sits in memory: `name`, `base`, `data` and the size of its bss."""

    def __init__(self, name, base, data, bss, ctors=(0, 0)):
        self.name, self.base, self.data, self.bss, self.ctors = name, base, data, bss, ctors
        self.blocks = []  # Modules the crt0 copies elsewhere: the static module's ITCM and DTCM

    @property
    def end(self):
        return self.base + len(self.data)

    def block(self, address, size=1):
        """What holds the `size` bytes at `address`: the module, one of its blocks, or None."""
        if self.base <= address <= self.end - size:
            return self
        for b in self.blocks:
            if b.base <= address <= b.end - size:
                return b
        return None

    def word(self, address):
        b = self.block(address, 4)
        return struct.unpack_from("<I", b.data, address - b.base)[0]

    def half(self, address):
        b = self.block(address, 2)
        return struct.unpack_from("<H", b.data, address - b.base)[0]


def decompress_backward(blob):
    """Undo the SDK's backward LZ (MIi_UncompressBackward): the footer sits at the end of `blob`."""
    lengths, extra = struct.unpack_from("<2I", blob, len(blob) - 8)
    compressed, header = lengths & 0xFFFFFF, lengths >> 24
    out = bytearray(blob) + bytearray(extra)
    source, stop, dest = len(blob) - header, len(blob) - compressed, len(out)
    while source > stop:
        source -= 1
        flags = out[source]
        for _ in range(8):
            if source <= stop:
                break
            if flags & 0x80:
                source -= 2
                pair = out[source] | out[source + 1] << 8
                distance, count = (pair & 0xFFF) + 3, (pair >> 12) + 3
                for _ in range(count):
                    dest -= 1
                    out[dest] = out[dest + distance]
            else:
                source -= 1
                dest -= 1
                out[dest] = out[source]
            flags = flags << 1 & 0xFF
    return bytes(out)


def load(path):
    """The static module and the ten overlays of the ROM at `path`, decompressed."""
    rom = open(path, "rb").read()
    offset, entry, base, size = struct.unpack_from("<4I", rom, HEADER_ARM9_OFFSET)
    arm9 = rom[offset:offset + size]
    params = arm9.find(MODULE_PARAMS_MAGIC) - 0x1C
    autoload = struct.unpack_from("<7I", arm9, params)
    if autoload[5]:
        packed = autoload[5] - base
        arm9 = decompress_backward(arm9[:packed]) + arm9[packed:]
    modules = [Module("arm9", base, arm9, autoload[4] - autoload[3])]
    modules[0].params = autoload
    # What follows the start of the bss in the file is the autoload blocks (ITCM and DTCM), which the crt0
    # copies away before clearing it: it isn't there while the game runs.
    modules[0].data, modules[0].image = arm9[:autoload[3] - base], arm9
    # Each entry of the crt0's autoload list: where the block goes, its size and its bss.
    first = autoload[2] - base
    for name, at in zip(("ITCM", "DTCM"), range(autoload[0] - base, autoload[1] - base, 12)):
        where, length, bss = struct.unpack_from("<3I", arm9, at)
        modules[0].blocks.append(Module(name, where, arm9[first:first + length], bss))
        first += length
    modules[0].entry = entry
    # The 12 bytes the SDK puts after the module (the "nitrocode" footer) count in the listed hash.
    modules[0].footer = rom[offset + size:offset + size + 12]
    table, table_size = struct.unpack_from("<2I", rom, HEADER_OVERLAY_TABLE)
    fat = struct.unpack_from("<I", rom, HEADER_FAT_OFFSET)[0]
    for at in range(table, table + table_size, OVERLAY_ENTRY.size):
        number, address, size, bss, ctor0, ctor1, file, flags = OVERLAY_ENTRY.unpack_from(rom, at)
        first, last = struct.unpack_from("<2I", rom, fat + 8 * file)
        blob = rom[first:last]
        if flags & OVERLAY_COMPRESSED:
            blob = decompress_backward(blob[:flags & 0xFFFFFF])
        modules.append(Module(OVERLAY_NAMES[number], address, blob[:size], bss, (ctor0, ctor1)))
    return modules


if __name__ == "__main__":
    listed = dict(reversed(line.split(" *")) for line in open(sys.argv[2]).read().split("\n") if line)
    listed = {os.path.basename(k).split(".")[0]: v for k, v in listed.items()}
    for m in load(sys.argv[1]):
        sha = hashlib.sha1(getattr(m, "image", m.data) + getattr(m, "footer", b"")).hexdigest()
        print("%-10s %08X..%08X bss %6X  %s %s" % (m.name, m.base, m.end, m.bss, sha,
              "same as the list" if listed.get(m.name) == sha else "DIFFERS"))
    print("params", " ".join("%08X" % v for v in load(sys.argv[1])[0].params))
