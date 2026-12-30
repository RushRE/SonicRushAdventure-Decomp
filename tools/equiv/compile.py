"""Sonic Rush Adventure equivalence check: compiles the decompilation's C for the ARM9 with GCC.

The game was built with Metrowerks' mwccarm, which this check does without: devkitARM's GCC compiles
the same C, with NON_MATCHING defined, so what is checked is always the C and never the assembly kept
beside it. Every function keeps its own section, in source order, and calls between functions stay
calls, as in the original.

    py tools/equiv/compile.py [file ...]        compile all the C, or the files named; report the errors

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import collections
import glob
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

TOOLCHAIN = os.environ.get("EQUIV_TOOLCHAIN", "C:/devkitPro/devkitARM/bin/arm-none-eabi-")
OBJECTS = "build/equiv/obj"
# Half of a 32 thread machine; build/equiv/workers.txt has another number where several copies of the project share it.
WORKERS = int(open("build/equiv/workers.txt").read()) if os.path.exists("build/equiv/workers.txt") else 16
# config.mk's defines for the ARM9 of the European revision 1, without matching.
DEFINES = """-DRUSH2 -DRUSH_REV01 -DRUSH_EUROPE -DRUSH_NOT_MATCHING -DSDK_CODE_ARM -DSDK_FINALROM
-DNNS_FINALROM -DSDK_ARM9 -D_NITRO -DSDK_TS""".split()
# common.mk's language choices in GCC's terms: -char signed, -enum int, -inline noauto, wrapping
# arithmetic and no type based aliasing (mwcc assumes neither).
LANGUAGE = """-fsigned-char -fno-short-enums -fno-strict-aliasing -fwrapv -fno-builtin -ffreestanding
-fno-delete-null-pointer-checks -fno-inline-functions -fno-inline-small-functions
-fno-inline-functions-called-once -fno-optimize-sibling-calls -fno-ipa-cp -fno-ipa-sra -fno-ipa-ra
-fno-ipa-pure-const -fno-ipa-icf -fno-ipa-modref -fno-ipa-reference -fno-partial-inlining
-fno-tree-loop-distribute-patterns -fno-toplevel-reorder -fno-common -ffunction-sections
-fkeep-static-functions""".split()
# mwcc follows the ATPCS of before the EABI: 8 byte values are aligned to 4 (an OSThread is 0xC0 bytes, which
# the game's own memset of a Thread shows) and take any pair of registers; a struct isn't padded to a word.
MACHINE = """-march=armv5te -mtune=arm946e-s -marm -mthumb-interwork -mfloat-abi=soft -mabi=atpcs
-mstructure-size-boundary=8""".split()
# The same C with what it leaves unset filled in two ways, for the files GCC finds something unset in.
UNSET = {".p": "-ftrivial-auto-var-init=pattern", ".z": "-ftrivial-auto-var-init=zero"}
INCLUDES = """-include tools/equiv/gcc_prefix.h -Ibuild/equiv/include -I. -Iinclude -Iinclude/library
-Ilib/include -Ilib/include/dwc/gs -Itools/equiv/include""".split()
COMMON = [*DEFINES, *MACHINE, *LANGUAGE, *INCLUDES, "-O1", "-gdwarf-4", "-gstrict-dwarf", "-fdata-sections", "-Wmaybe-uninitialized", "-Wuninitialized", "-fmax-errors=20", "-fms-extensions", "-fpermissive", "-fshort-wchar"]


def object_of(source):
    """The object file of a C or C++ file of the project."""
    return os.path.join(OBJECTS, source.replace("\\", "/").replace("/", "_") + ".o").replace("\\", "/")


def sources():
    """The game's own C and C++ files; the ones of the contest cartridge are another program."""
    found = glob.glob("src/**/*.c", recursive=True) + glob.glob("src/**/*.cpp", recursive=True)
    return sorted(f.replace("\\", "/") for f in found if "contest" not in f)


def read(source):
    """The text of a source file; one of them is UTF-16, which mwcc reads and GCC doesn't."""
    blob = open(source, "rb").read()
    return blob.decode("utf-16" if blob[:2] == b"\xff\xfe" else "utf-8", "replace").replace("\r\n", "\n")


# GCC's own notes in its assembly (-dP): a call, with the registers it passes arguments in.
CALL_NOTE = re.compile(r"^@\((?:call_insn|jump_insn)\S* ")
ARGUMENT_NOTE = re.compile(r"\(expr_list:(\w+) \(use \(reg\S*:\w+ ([0-3]) r[0-3]\b")
# How much of a register counts: all of it, 16 bits or 8, as engine.cpp numbers them.
WIDTHS = {"SI": 1, "SF": 1, "DI": 1, "DF": 1, "HI": 2, "QI": 3}


def note_calls(text):
    """GCC's assembly with a table, .equiv_calls, of each call's return address and argument registers.

    A call through a pointer has no name to look its prototype up by; this is what tells its arguments.
    """
    lines, table, mask, reading = [], [], None, False
    for line in text.split("\n"):
        if line.startswith("@("):
            reading = bool(CALL_NOTE.match(line))
            mask = 0 if reading else None
        if line.startswith("@"):
            if reading:
                for m in ARGUMENT_NOTE.finditer(line):
                    if m[1] == "DI":
                        mask |= 0x11 << 4 * int(m[2])
                    else:
                        mask |= WIDTHS.get(m[1], 1) << 4 * int(m[2])
            continue
        lines.append(line)
        if mask is not None and re.match(r"\s+(bl|blx|bx|b)\w*\s", line):
            lines.append(".Lequiv%d:" % len(table))
            table.append(mask)
            mask = None
    lines.append('\t.section .equiv_calls,"",%progbits')
    lines += ["\t.word .Lequiv%d, %d" % (i, m) for i, m in enumerate(table)]
    return "\n".join(lines) + "\n"


def compile_one(source, extra=(), output=None):
    """Compile one file; returns (source, GCC's messages), empty when it compiled."""
    output = output or object_of(source)
    os.makedirs(os.path.dirname(output), exist_ok=True)
    cplus = source.endswith("pp")
    language = ["-std=gnu++98", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics"] if cplus else ["-std=gnu99"]
    blob = read(source).encode("utf-8")
    line = b'#line 1 "' + source.encode() + b'"\n'
    run = subprocess.run([TOOLCHAIN + "gcc", *COMMON, *language, *extra, "-I" + os.path.dirname(source),
                          "-x", "c++" if cplus else "c", "-S", "-dP", "-", "-o", "-"],
                         input=line + blob, capture_output=True)
    messages = run.stderr
    if run.returncode == 0:
        run = subprocess.run([TOOLCHAIN + "gcc", *MACHINE, "-x", "assembler", "-c", "-", "-o", output],
                             input=note_calls(run.stdout.decode("utf-8")).encode("utf-8"), capture_output=True)
        if not extra:
            for ending, option in UNSET.items():
                if os.path.exists(output + ending):
                    os.remove(output + ending)
                if b"uninitialized]" in messages:
                    failed = compile_one(source, [option], output + ending)[1]
                    if failed:
                        return source, failed
    return source, "" if run.returncode == 0 else run.stderr.decode("utf-8", "replace") or "failed"


def compile_all(files, extra=()):
    """Compile `files` in threads; returns the messages of those that failed, by file, in order."""
    with ThreadPoolExecutor(WORKERS) as pool:
        return {f: text for f, text in pool.map(lambda f: compile_one(f, extra), files) if text}


if __name__ == "__main__":
    chosen = sys.argv[1:] or sources()
    failed = compile_all(chosen)
    print("%d files, %d compiled" % (len(chosen), len(chosen) - len(failed)))
    places = collections.Counter()
    for text in failed.values():
        places.update(set(re.findall(r"^(\S.*?error: .*)$", text, re.M)))
    for place, count in places.most_common(60):
        print("%4d %s" % (count, place[:200]))
