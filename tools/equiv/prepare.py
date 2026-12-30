"""Sonic Rush Adventure equivalence check: the headers the project's build generates.

The build makes nitro/fx/fx_const.h with a host tool (tools/gen_fx_consts); the check has no host
C compiler to count on, so the same table is written here from the same fx_const.csv.
The index headers of the game's archives (resources/...) come from tools/romextract and
tools/archivepackex, run on the ROM, and are copied to the same folder.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import math
import os
import re
import sys

GENERATED = "build/equiv/include"
# The fixed point types of tools/gen_fx_consts/fx_data.c: integer bits and fraction bits.
FX_TYPES = {"fx32": (19, 12), "fx64": (51, 12), "fx64c": (31, 32), "fx16": (3, 12)}


def fixed(value, fraction):
    """`value` with `fraction` bits after the point, rounded as fx_encode.c's MakeFix does."""
    magnitude = abs(value)
    whole = math.floor(magnitude)
    part = int((magnitude - whole) * (1 << fraction) + 0.5) & ((1 << fraction) - 1)
    return (whole << fraction) + part if value >= 0 else -((whole << fraction) + part)


def write_fx_const():
    """Write nitro/fx/fx_const.h below GENERATED."""
    lines = ["#ifndef NITRO_FX_FX_CONST_H_", "#define NITRO_FX_FX_CONST_H_", ""]
    for row in open("tools/gen_fx_consts/fx_const.csv", encoding="ascii"):
        if row.startswith("#") or not row.strip():
            continue
        name, kind, value = row.strip().split(",")[:3]
        whole, fraction = FX_TYPES[kind]
        size = (whole + fraction + 1) // 8
        number = fixed(float(value), fraction) & ((1 << 8 * size) - 1)
        lines.append("#define %s ((%s)0x%0*X%s)" % ((kind + "_" + name).upper()[:31], kind, 2 * size,
                                                    number, {2: "", 4: "L", 8: "LL"}[size]))
    path = os.path.join(GENERATED, "nitro/fx/fx_const.h")
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w", encoding="ascii", newline="\n") as out:
        out.write("\n".join(lines + ["", "#endif", ""]))


def write_cplusplus_headers():
    """Copies of three SDK headers with what mwcc's C++ takes and standard C++ doesn't put right."""
    for name, pattern, new in (
            # A register read whole into its struct: C++ copies no volatile struct.
            ("nitro/gx/gx.h", r"return \*\(volatile (GXS?DispCnt) \*\)", r"return *(\1 *)"),
            ("nitro/gx/gx_bgctrl.h", r"return \*\(volatile (\w+) \*\)", r"return *(\1 *)"),
            # The struct's tag and its volatile typedef share a name.
            ("nitro/os/common/spinLock_shared.h", r"typedef volatile struct OSLockWord\b", "typedef struct OSLockWord"),
            # Declared a second time, outside the first one's extern "C".
            ("nitro/os/alarm.h", r"void OS_InitAlarm\(void\);", "")):
        original = open("lib/include/" + name, encoding="utf-8").read()
        text, count = re.subn(pattern, new, original)
        if not count:
            sys.exit("%s no longer has what prepare.py corrects" % name)
        path = os.path.join(GENERATED, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8", newline="\n") as out:
            out.write("#ifdef __cplusplus\n%s\n#else\n%s\n#endif\n" % (text, original))


if __name__ == "__main__":
    write_fx_const()
    write_cplusplus_headers()
