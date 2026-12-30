"""Sonic Rush Adventure equivalence check: the prototypes GCC writes in an object's debug information.

Reads DWARF 4 as GCC writes it with -gdwarf-4 -gstrict-dwarf, and only what the check needs: every
function defined or called, with the type of its result and of its parameters.

Version 0.1, 30-12-2026. Author: Sebastian Toyos.
"""
import struct

TAG_ARRAY, TAG_CLASS, TAG_ENUM, TAG_PARAMETER, TAG_POINTER, TAG_COMPILE_UNIT = 0x01, 0x02, 0x04, 0x05, 0x0F, 0x11
TAG_STRUCT, TAG_TYPEDEF, TAG_UNION, TAG_VARIADIC, TAG_REFERENCE, TAG_SUBRANGE = 0x13, 0x16, 0x17, 0x18, 0x10, 0x21
TAG_BASE, TAG_CONST, TAG_SUBPROGRAM, TAG_VOLATILE, TAG_MEMBER_POINTER, TAG_ROUTINE = 0x24, 0x26, 0x2E, 0x35, 0x1F, 0x15
AT_NAME, AT_SIZE, AT_LOW_PC, AT_ORIGIN, AT_COUNT, AT_UPPER = 0x03, 0x0B, 0x11, 0x31, 0x37, 0x2F
AT_PROTOTYPED, AT_DECLARATION, AT_ENCODING, AT_SPECIFICATION, AT_TYPE, AT_LINKAGE = 0x27, 0x3C, 0x3E, 0x47, 0x49, 0x6E
SIGNED = (0x05, 0x06, 0x0D)  # DW_ATE_signed, signed_char, signed_fixed
# engine.cpp's kinds of parameter.
WORD, U8, S8, U16, S16, POINTER, DOUBLE_WORD, RAW, VOID, UNKNOWN = range(10)


class Die:
    __slots__ = ("tag", "attributes", "children")

    def __init__(self, tag, attributes):
        self.tag, self.attributes, self.children = tag, attributes, []


def uleb(data, at):
    value = shift = 0
    while True:
        b = data[at]
        at += 1
        value |= (b & 0x7F) << shift
        shift += 7
        if b < 0x80:
            return value, at


def sleb(data, at):
    value, start = 0, at
    value, at = uleb(data, at)
    bits = 7 * (at - start)
    return (value - (1 << bits) if value >> bits - 1 & 1 else value), at


def abbreviations(data, at):
    table = {}
    while True:
        code, at = uleb(data, at)
        if not code:
            return table
        tag, at = uleb(data, at)
        children, at = data[at], at + 1
        attributes = []
        while True:
            name, at = uleb(data, at)
            form, at = uleb(data, at)
            if not name and not form:
                break
            attributes.append((name, form))
        table[code] = (tag, children, attributes)


def text(data, at):
    return data[at:data.index(b"\0", at)].decode("utf-8", "replace")


def read(e):
    """All the entries of an elf.Elf's .debug_info: {offset: Die}."""
    info, abbrev, strings = (e.section(n) for n in (".debug_info", ".debug_abbrev", ".debug_str"))
    dies = {}
    if info is None:
        return dies
    data, strings, at = info.data, strings.data if strings else b"", 0
    tables = {}
    while at < len(data):
        unit = at
        length, version, where, size = struct.unpack_from("<IHIB", data, at)
        if version != 4:
            raise ValueError("DWARF %d where 4 was asked for" % version)
        end, at = at + 4 + length, at + 11
        table = tables.setdefault(where, abbreviations(abbrev.data, where))
        stack = []
        while at < end:
            offset = at
            code, at = uleb(data, at)
            if not code:
                if stack:
                    stack.pop()
                continue
            tag, children, attributes = table[code]
            values = {}
            for name, form in attributes:
                if form in (0x0B, 0x0C, 0x11):       # data1, flag, ref1
                    value, at = data[at], at + 1
                elif form in (0x05, 0x12):           # data2, ref2
                    value, at = struct.unpack_from("<H", data, at)[0], at + 2
                elif form in (0x06, 0x13, 0x17, 0x01):  # data4, ref4, sec_offset, addr
                    value, at = struct.unpack_from("<I", data, at)[0], at + 4
                elif form in (0x07, 0x20):           # data8, ref_sig8
                    value, at = struct.unpack_from("<Q", data, at)[0], at + 8
                elif form == 0x0E:                   # strp
                    value, at = text(strings, struct.unpack_from("<I", data, at)[0]), at + 4
                elif form == 0x08:                   # string
                    value = text(data, at)
                    at = data.index(b"\0", at) + 1
                elif form == 0x0D:
                    value, at = sleb(data, at)
                elif form == 0x0F:
                    value, at = uleb(data, at)
                elif form == 0x19:                   # flag_present
                    value = 1
                elif form in (0x18, 0x09):           # exprloc, block
                    count, at = uleb(data, at)
                    value, at = None, at + count
                elif form == 0x0A:                   # block1
                    value, at = None, at + 1 + data[at]
                else:
                    raise ValueError("DWARF form %X" % form)
                if form in (0x11, 0x12, 0x13):
                    value += unit
                values[name] = value
            die = dies[offset] = Die(tag, values)
            if stack:
                stack[-1].children.append(die)
            if children:
                stack.append(die)
        at = end
    return dies


def size_of(dies, offset):
    """Bytes of a type; 0 for void, a function, or something incomplete."""
    for _ in range(64):
        die = dies.get(offset)
        if die is None:
            return 0
        a = die.attributes
        if die.tag == TAG_ARRAY:
            count = 1
            for child in die.children:
                if child.tag == TAG_SUBRANGE:
                    count *= child.attributes.get(AT_COUNT, child.attributes.get(AT_UPPER, -1) + 1) or 0
            return count * size_of(dies, a.get(AT_TYPE))
        if AT_SIZE in a:
            return a[AT_SIZE]
        if die.tag in (TAG_POINTER, TAG_REFERENCE):
            return 4
        if die.tag in (TAG_TYPEDEF, TAG_CONST, TAG_VOLATILE):
            offset = a.get(AT_TYPE)
            continue
        return 0
    return 0


def strip(dies, offset):
    """(the type behind typedefs, const and volatile, whether a const was among them)."""
    constant = False
    while offset in dies and dies[offset].tag in (TAG_TYPEDEF, TAG_CONST, TAG_VOLATILE):
        constant |= dies[offset].tag == TAG_CONST
        offset = dies[offset].attributes.get(AT_TYPE)
    return dies.get(offset), constant


def kind_of(dies, offset):
    """An engine parameter for a type: (kind, whether it points at something constant, size)."""
    if offset is None:
        return VOID, 0, 0
    die, _ = strip(dies, offset)
    if die is None:
        return VOID, 0, 0
    size = size_of(dies, offset)
    if die.tag in (TAG_POINTER, TAG_REFERENCE):
        pointed = die.attributes.get(AT_TYPE)
        _, constant = strip(dies, pointed)
        return POINTER, int(constant), min(size_of(dies, pointed), 0xFFFF) if pointed is not None else 0
    if die.tag in (TAG_STRUCT, TAG_UNION, TAG_CLASS, TAG_MEMBER_POINTER):
        return RAW, 0, (size + 3) // 4
    if size == 8:
        return DOUBLE_WORD, 0, 0
    signed = die.attributes.get(AT_ENCODING) in SIGNED
    if size == 1:
        return S8 if signed else U8, 0, 0
    if size == 2:
        return S16 if signed else U16, 0, 0
    return WORD, 0, 0


def prototypes(e):
    """{function: (result, [parameters], variadic, defined here)} with engine parameters."""
    dies, found = read(e), {}
    for die in dies.values():
        if die.tag != TAG_SUBPROGRAM:
            continue
        parts, seen = [die], die
        while (link := seen.attributes.get(AT_SPECIFICATION, seen.attributes.get(AT_ORIGIN))) in dies:
            seen = dies[link]
            parts.append(seen)
        name = next((p.attributes[k] for k in (AT_LINKAGE, AT_NAME) for p in parts if k in p.attributes), None)
        if name is None:
            continue
        kind = next((p.attributes[AT_TYPE] for p in parts if AT_TYPE in p.attributes), None)
        # A definition's own list may lack the type of a parameter, which its origin has.
        source = next((p for p in parts if any(c.tag == TAG_PARAMETER and AT_TYPE in c.attributes for c in p.children)), die)
        parameters = [kind_of(dies, c.attributes.get(AT_TYPE)) for c in source.children if c.tag == TAG_PARAMETER]
        variadic = any(c.tag == TAG_VARIADIC for c in source.children)
        defined = not any(AT_DECLARATION in p.attributes for p in parts[:1])
        prototyped = any(AT_PROTOTYPED in p.attributes for p in parts) or name.startswith("_Z") or defined
        result = kind_of(dies, kind)
        if result[0] == RAW:  # a struct comes back through a pointer the caller passes first (AAPCS, 5.4)
            words = result[2]
            result = (VOID, 0, 0) if size_of(dies, kind) > 4 else (WORD, 0, 0)
            if result[0] == VOID:
                parameters = [(POINTER, 0, 4 * words)] + parameters
        entry = (result[0] if prototyped else UNKNOWN, parameters, variadic, defined)
        if name not in found or defined and not found[name][3]:
            found[name] = entry
    return found
