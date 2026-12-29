#!/usr/bin/env python3
"""
dumpkeymap.py - list the 8-bit bytes (0x80-0xFF) an Amiga keymap file
(Devs:Keymaps/xxx, an AmigaDOS hunk file holding a KeyMapNode) can give,
to find which charset it uses.

    python3 -I dumpkeymap.py osloc/Keymaps/ruswin [more keymaps...]

For each byte: the keys giving it, and how it reads in a few charsets.
The charset where the bytes make sense (letters of the language, not
symbols) is the one of the keymap.
"""
import struct
import sys

HUNK_HEADER, HUNK_CODE, HUNK_DATA, HUNK_BSS = 0x3F3, 0x3E9, 0x3EA, 0x3EB
HUNK_RELOC32, HUNK_SYMBOL, HUNK_DEBUG, HUNK_END = 0x3EC, 0x3F0, 0x3F1, 0x3F2

KCF_SHIFT, KCF_ALT, KCF_CONTROL = 0x01, 0x02, 0x04
KCF_DOWNUP, KCF_DEAD, KCF_STRING, KCF_NOP = 0x08, 0x20, 0x40, 0x80
DPF_MOD, DPF_DEAD = 0x01, 0x08

# Amiga-1251: windows-1251 C0-FF, Latin-1 A0-BF except 4 bytes
AMIGA1251 = {0xA4: 0x20AC, 0xA8: 0x0401, 0xAA: 0x2116, 0xB8: 0x0451}

CHARSETS = ["latin-1", "iso8859-2", "iso8859-7", "iso8859-9",
            "cp1251", "amiga-1251"]


def decode(cs, b):
    if cs == "amiga-1251":
        if b >= 0xC0:
            return bytes([b]).decode("cp1251")
        if b in AMIGA1251:
            return chr(AMIGA1251[b])
        return chr(b) if b >= 0xA0 else "."
    try:
        c = bytes([b]).decode(cs)
    except UnicodeDecodeError:
        return "."
    return c if ord(c) >= 0xA0 else "."


def load_hunks(data):
    """First loadable hunk with its RELOC32 applied (keymaps have one)."""
    pos = 0

    def u32():
        nonlocal pos
        v = struct.unpack_from(">I", data, pos)[0]
        pos += 4
        return v

    if u32() != HUNK_HEADER:
        raise ValueError("not a hunk file")
    while u32():          # resident library names, none expected
        pass
    _table_size, first, last = u32(), u32(), u32()
    sizes = [u32() & 0x3FFFFFFF for _ in range(last - first + 1)]
    hunks = []
    cur = None
    while pos < len(data):
        t = u32() & 0x3FFFFFFF
        if t in (HUNK_CODE, HUNK_DATA):
            n = u32() * 4
            cur = bytearray(data[pos:pos + n])
            cur += bytes(sizes[len(hunks)] * 4 - n) if sizes[len(hunks)] * 4 > n else b""
            pos += n
            hunks.append(cur)
        elif t == HUNK_BSS:
            cur = bytearray(u32() * 4)
            hunks.append(cur)
        elif t == HUNK_RELOC32:
            while True:
                n = u32()
                if n == 0:
                    break
                target = u32()
                for _ in range(n):
                    off = u32()
                    v = struct.unpack_from(">I", cur, off)[0]
                    # one hunk: a pointer is an offset in it, keep it
                    if target != 0:
                        raise ValueError("multi-hunk keymaps not handled")
                    struct.pack_into(">I", cur, off, v)
        elif t in (HUNK_SYMBOL,):
            while True:
                n = u32()
                if n == 0:
                    break
                pos += n * 4 + 4
        elif t == HUNK_DEBUG:
            pos += u32() * 4
        elif t == HUNK_END:
            pass
        else:
            raise ValueError("hunk type %x not handled" % t)
    return hunks[0]


def qual_names(types, i):
    """Qualifier combination of the i-th byte of a plain key entry,
    i = 0 for no qualifier (last byte of the ULONG)."""
    q = []
    order = []
    if types & KCF_SHIFT:
        order.append("shift")
    if types & KCF_ALT:
        order.append("alt")
    if types & KCF_CONTROL:
        order.append("ctrl")
    for bit, name in enumerate(order):
        if i & (1 << bit):
            q.append(name)
    return "+".join(q) if q else "-"


def scan(path):
    data = open(path, "rb").read()
    h = load_hunks(data)
    p32 = lambda o: struct.unpack_from(">I", h, o)[0]
    name_ptr = p32(10)
    name = h[name_ptr:h.index(0, name_ptr)].decode("latin-1") if name_ptr else "?"
    km = 14
    lo_types, lo_map = p32(km), p32(km + 4)
    hi_types, hi_map = p32(km + 16), p32(km + 20)

    found = {}  # byte -> list of "key qual"

    def add(b, what):
        if b >= 0x80:
            found.setdefault(b, []).append(what)

    for base_code, types_ptr, map_ptr, count in ((0x00, lo_types, lo_map, 0x40),
                                                  (0x40, hi_types, hi_map, 0x28)):
        for k in range(count):
            code = base_code + k
            types = h[types_ptr + k]
            entry = p32(map_ptr + 4 * k)
            if types & KCF_NOP:
                continue
            nq = 1 << bin(types & 7).count("1")
            if types & KCF_STRING:
                for i in range(nq):
                    ln, off = h[entry + 2 * i], h[entry + 2 * i + 1]
                    for b in h[entry + off:entry + off + ln]:
                        add(b, "%02X %s str" % (code, qual_names(types, i)))
            elif types & KCF_DEAD:
                for i in range(nq):
                    flag, val = h[entry + 2 * i], h[entry + 2 * i + 1]
                    if flag == 0:
                        add(val, "%02X %s" % (code, qual_names(types, i)))
                    elif flag & DPF_MOD:
                        # translation table of the dead key combinations
                        for b in h[entry + val:entry + val + 16]:
                            add(b, "%02X %s dead" % (code, qual_names(types, i)))
            else:
                for i in range(min(nq, 4)):
                    add((entry >> (8 * i)) & 0xFF,
                        "%02X %s" % (code, qual_names(types, i)))
    return name, found


def main():
    for path in sys.argv[1:]:
        try:
            name, found = scan(path)
        except Exception as e:  # report and go on with the next file
            print("== %s: %s" % (path, e))
            continue
        print("== %s (keymap name \"%s\"), %d bytes >= 0x80" %
              (path, name, len(found)))
        print("byte  " + " ".join("%-10s" % c for c in CHARSETS) + " keys")
        for b in sorted(found):
            row = " ".join("%-10s" % decode(c, b) for c in CHARSETS)
            keys = ", ".join(sorted(set(found[b]))[:3])
            print("  %02X  %s %s" % (b, row, keys))
        print()


if __name__ == "__main__":
    main()
