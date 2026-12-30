"""Sonic Rush Adventure equivalence check: the engine's ARM interpreter against another one.

Writes thousands of short random programs in ARM and Thumb, runs each on the engine and on qemu-arm,
which shares no code with it, and compares every register, the flags and the memory written.

    py tools/equiv/cputest.py [programs] [seed]

On Windows qemu-arm is the one inside WSL. A control runs first: with one result changed on purpose,
the comparison has to fail.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import os
import random
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import compile as build

FOLDER = "build/equiv/cputest"
ENGINE = os.path.abspath("build/equiv/engine" + (".exe" if os.name == "nt" else ""))
DATA = 0x02100000       # the memory the programs use, 256 bytes around it
WINDOWS = 128           # how far below DATA the compared memory starts
BLOB = 0x03000000       # engine.cpp's BLOB_BASE: both sides run the programs at the same address
INTERESTING = [0, 1, 2, 0x7F, 0x80, 0xFF, 0x7FFF, 0x8000, 0xFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF, 0xFFFFFFFE]


def value(rng):
    return rng.choice(INTERESTING) if rng.random() < 0.5 else rng.getrandbits(32)


def arm(rng):
    """One ARM instruction that stays inside the program and its memory. r10 points at the memory."""
    cond = rng.choice([14, 14, 14, rng.randrange(14)]) << 28
    rd, rn, rm, rs = (rng.randrange(10) for _ in range(4))
    kind = rng.randrange(12)
    if kind < 3:  # data processing, immediate or shifted by a constant or a register
        op, s = rng.randrange(16), rng.randrange(2)
        if 8 <= op <= 11:
            s, rd = 1, 0  # TST, TEQ, CMP, CMN have no destination
        if op in (13, 15):
            rn = 0  # MOV and MVN have one operand
        w = cond | op << 21 | s << 20 | rn << 16 | rd << 12
        if kind == 0:
            return w | 1 << 25 | rng.getrandbits(12)
        if kind == 1:
            return w | rng.getrandbits(5) << 7 | rng.randrange(4) << 5 | rm
        return w | rs << 8 | rng.randrange(4) << 5 | 1 << 4 | rm
    if kind == 3:  # MUL, MLA
        while rd == rm:
            rd = rng.randrange(10)
        accumulate = rng.randrange(2)
        return cond | accumulate << 21 | rng.randrange(2) << 20 | rd << 16 | (rn if accumulate else 0) << 12 | rs << 8 | 0x90 | rm
    if kind == 4:  # long multiplications
        low, high = rng.sample([x for x in range(10) if x != rm], 2)
        return cond | 1 << 23 | rng.randrange(8) << 20 | high << 16 | low << 12 | rs << 8 | 0x90 | rm
    if kind == 5:  # the ARMv5TE's 16 bit multiplications
        op = rng.randrange(4)
        x = rng.randrange(4)
        low, high = rng.sample(range(10), 2)
        accumulate = op in (0, 2) or (op == 1 and not x & 1)
        return cond | 1 << 24 | op << 21 | high << 16 | (low if accumulate else 0) << 12 | rs << 8 | 0x80 | x << 5 | rm
    if kind == 6:
        return cond | 0x016F0F10 | rd << 12 | rm if rng.random() < 0.4 else cond | 0x01000050 | rng.randrange(4) << 21 | rn << 16 | rd << 12 | rm
    if kind in (7, 8):  # words and bytes
        size = rng.randrange(2)
        offset = rng.randrange(0, 120, 1 if size else 4)
        return cond | 0x05000000 | rng.randrange(2) << 23 | size << 22 | rng.randrange(2) << 20 | 10 << 16 | rd << 12 | offset
    if kind == 9:  # halfwords, signed ones, pairs
        op = rng.choice([(1, 1), (1, 2), (1, 3), (0, 1), (0, 2), (0, 3)])
        pair = op[0] == 0 and op[1] > 1
        offset = rng.randrange(0, 112, 8 if pair else 2)
        if pair:
            rd &= 6
        return cond | 0x01400000 | rng.randrange(2) << 23 | op[0] << 20 | 10 << 16 | rd << 12 | (offset & 0xF0) << 4 | 0x90 | op[1] << 5 | offset & 15
    if kind == 10:  # LDM, STM without writeback, and with it through r11
        base = rng.choice([10, 11])
        return cond | 0x08000000 | rng.randrange(4) << 23 | (base == 11) << 21 | rng.randrange(2) << 20 | base << 16 | rng.randrange(1, 1 << 7)
    # a word with writeback through r11
    return cond | 0x04000000 | rng.randrange(2) << 23 | rng.randrange(2) << 20 | 11 << 16 | rd << 12 | 4 if rng.random() < 0.5 \
        else cond | 0x05200000 | rng.randrange(2) << 23 | rng.randrange(2) << 20 | 11 << 16 | rd << 12 | 4


def thumb(rng):
    """One Thumb instruction that stays inside. r7 points at the memory."""
    rd, rs, rn, kind = rng.randrange(7), rng.randrange(7), rng.randrange(7), rng.randrange(9)
    if kind == 0:
        return rng.randrange(3) << 11 | rng.getrandbits(5) << 6 | rs << 3 | rd
    if kind == 1:
        return 3 << 11 | rng.randrange(4) << 9 | rn << 6 | rs << 3 | rd
    if kind == 2:
        return (4 + rng.randrange(4)) << 11 | rd << 8 | rng.getrandbits(8)
    if kind in (3, 4):
        return 0x4000 | rng.randrange(16) << 6 | rs << 3 | rd
    if kind == 5:  # high registers
        return 0x4400 | rng.randrange(3) << 8 | 1 << 6 | (rng.randrange(8, 10) - 8) << 3 | rd
    if kind == 6:
        size = rng.randrange(3)
        return (12 + 2 * size + rng.randrange(2)) << 11 | rng.randrange(16) << 6 | 7 << 3 | rd
    if kind == 7:
        return 0xA800 | rd << 8 | rng.getrandbits(5)
    return 0xB000 | rng.randrange(2) << 7 | rng.randrange(4) << 1


def programs(count, seed):
    """[(thumb, registers, flags, code)]: each a few instructions, some of them skipped by branches."""
    rng, result = random.Random(seed), []
    for _ in range(count):
        is_thumb = rng.random() < 0.4
        code = []
        for _ in range(rng.randrange(1, 9)):
            if rng.random() < 0.1:
                code.append(rng.choice([0xD000 | rng.randrange(14) << 8]) if is_thumb else rng.randrange(14) << 28 | 0x0A000000)
                code.append(thumb(rng) if is_thumb else arm(rng))
            code.append(thumb(rng) if is_thumb else arm(rng))
        # A branch above skips one instruction: its offset 0 is two instructions ahead.
        code += [0x46C0, 0x46C0] if is_thumb else [0xE1A00000, 0xE1A00000]
        registers = [value(rng) for _ in range(15)]
        registers[13] = DATA + 0x400
        registers[7 if is_thumb else 10] = DATA
        if not is_thumb:
            registers[11] = DATA
        result.append((is_thumb, registers, rng.getrandbits(4) << 28, code))
    return result


def write_engine_file(tests, path):
    with open(path, "wb") as out:
        for is_thumb, registers, flags, code in tests:
            body = struct.pack("<%d%s" % (len(code), "H" if is_thumb else "I"), *code)
            body += struct.pack("<H", 0xDF00) if is_thumb else struct.pack("<I", 0xEF000000)
            body += b"\0" * (-len(body) % 4)
            out.write(struct.pack("<20I", len(body), int(is_thumb), *registers, flags, 0, 0) + body)


# The same programs under Linux: each is entered with its registers and flags set and saves them at its end.
HARNESS = r"""
	.syntax unified
	.arch armv5te
	.section .run, "awx"
	.arm
	.global _start
_start:
	ldr r0, =tests
	str r0, current
next:
	ldr r12, current
	ldr r0, =tests_end
	cmp r12, r0
	bhs finish
	ldr r0, =memory_start
	mov r1, #0
	mov r2, #0x800
1:	str r1, [r0], #4
	subs r2, r2, #4
	bne 1b
	ldr r0, [r12, #68]
	msr cpsr_f, r0
	ldr r0, [r12, #4]
	add r1, r12, #80
	add r1, r1, r0
	str r1, entry
	add r12, r12, #8
	ldm r12!, {r0-r11}
	ldr sp, [r12, #4]
	ldr lr, [r12, #8]
	ldr r12, [r12]
	ldr pc, entry
	.ltorg
	.global done
done:
	str r12, saved+48
	adr r12, saved
	stm r12, {r0-r11}
	str sp, saved+52
	str lr, saved+56
	mrs r0, cpsr
	str r0, saved+60
	ldr r1, =memory_start+0x380
	mov r2, #64
	mov r3, #0
2:	rsb r3, r3, r3, lsl #5
	ldr r4, [r1], #4
	add r3, r3, r4
	subs r2, r2, #1
	bne 2b
	str r3, saved+64
	mov r0, #1
	adr r1, saved
	mov r2, #68
	mov r7, #4
	svc 0
	mov r0, #0
	msr cpsr_f, r0
	ldr r12, current
	ldr r0, [r12]
	add r12, r12, #80
	add r12, r12, r0
	str r12, current
	b next
finish:
	mov r0, #0
	mov r7, #1
	svc 0
entry:	.word 0
current: .word 0
saved:	.space 68
	.section .tests, "awx"
tests:
	.incbin "FILE"
tests_end:
	.section .memory, "aw", %nobits
memory_start:
	.space 0x1000
"""


def write_linux_program(tests, folder):
    """The programs as a Linux executable: each ends by jumping to `done` in the harness."""
    raw = bytearray()
    where = []
    for is_thumb, registers, flags, code in tests:
        body = struct.pack("<%d%s" % (len(code), "H" if is_thumb else "I"), *code)
        # To leave without touching a register: LDR PC, [PC, #-4]; from Thumb, through BX PC first.
        if is_thumb:
            body += b"\xC0\x46" * (len(body) // 2 % 2) + struct.pack("<2H", 0x4778, 0x46C0)
        body += struct.pack("<I", 0xE51FF004)
        where.append(len(raw) + 80 + len(body))
        body += b"\0\0\0\0"
        raw += struct.pack("<20I", len(body), int(is_thumb), *registers, flags, 0, 0) + body
    path = folder + "/tests.bin"
    for _ in range(2):  # the address of `done` is known after the first link
        open(path, "wb").write(raw)
        open(folder + "/harness.s", "w", newline="\n").write(HARNESS.replace("FILE", os.path.abspath(path).replace("\\", "/")))
        subprocess.run([build.TOOLCHAIN + "gcc", "-nostdlib", "-static", "-marm", "-march=armv5te", folder + "/harness.s", "-o", folder + "/tests.elf",
                        "-Wl,--section-start=.run=0x01000000", "-Wl,--section-start=.tests=0x%X" % BLOB, "-Wl,--section-start=.memory=0x%X" % (DATA - 0x400),
                        "-Wl,-z,max-page-size=4096", "-Wl,--no-warn-rwx-segments"], check=True)
        import elf
        done = next(s.value for s in elf.Elf(folder + "/tests.elf").symbols if s.name == "done")
        for at in where:
            struct.pack_into("<I", raw, at, done)


def linux_path(path):
    path = os.path.abspath(path).replace("\\", "/")
    return "/mnt/" + path[0].lower() + path[2:] if path[1] == ":" else path


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 20000
    seed = int(sys.argv[2]) if len(sys.argv) > 2 else 1
    os.makedirs(FOLDER, exist_ok=True)
    tests = programs(count, seed)
    write_engine_file(tests, FOLDER + "/engine.bin")
    write_linux_program(tests, FOLDER)
    prefix = ["wsl.exe", "-e"] if os.name == "nt" else []
    qemu = subprocess.run([*prefix, "qemu-arm", "-cpu", "arm946", linux_path(FOLDER + "/tests.elf")], capture_output=True)
    if qemu.returncode or len(qemu.stdout) != 68 * count:
        sys.exit("qemu-arm gave %d bytes of %d: %s" % (len(qemu.stdout), 68 * count, qemu.stderr[:300]))
    ours = subprocess.run([ENGINE, "--cpu", FOLDER + "/engine.bin"], capture_output=True, text=True).stdout.split("\n")
    wrong, control = [], 0
    for i, (is_thumb, registers, flags, code) in enumerate(tests):
        words = struct.unpack_from("<17I", qemu.stdout, 68 * i)
        fields = ours[i].split() if i < len(ours) else []
        theirs = ["%08X" % w for w in words[:15]] + ["".join(str(words[15] >> b & 1) for b in (31, 30, 29, 28, 27)), "0", "%08X" % words[16]]
        if fields != theirs:
            wrong.append((i, is_thumb, code, theirs, fields))
        changed = list(fields)
        changed[i % 15] = "%08X" % (int(changed[i % 15], 16) ^ 1)
        control += changed != theirs
    print("%d programs, %d instructions: %d differ; control: %d of %d changed results noticed" % (
        count, sum(len(t[3]) for t in tests), len(wrong), control, count))
    for i, is_thumb, code, theirs, fields in wrong[:12]:
        print(i, "thumb" if is_thumb else "arm", " ".join("%0*X" % (4 if is_thumb else 8, w) for w in code))
        print("   ", [(k, a, b) for k, (a, b) in enumerate(zip(theirs, fields)) if a != b][:6])
    sys.exit(bool(wrong) or control != count)


if __name__ == "__main__":
    main()
