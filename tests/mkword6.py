#!/usr/bin/env python3
"""Writes tests/data/word6.doc: a small Word 6.0 (nFib 101) document made from scratch for the .doc
reader's Word 6/95 path (tests/test_wp_parity2.c word6). Not Microsoft's file: built byte by byte from
the published layout, and checked by opening it in LibreOffice. Usage: mkword6.py OUT.doc"""
import struct, sys

def u8(v): return struct.pack('<B', v)
def u16(v): return struct.pack('<H', v & 0xFFFF)
def u32(v): return struct.pack('<I', v & 0xFFFFFFFF)

FCMIN = 0x400
# paragraphs: (text, istd, papx sprms, [(start, end, chpx sprms)])
TDEF = bytes([2]) + u16(0) + u16(2880) + u16(5760) + bytes(20)       # itcMac, rgdxaCenter, two TCs (10 bytes each)
TDEF = u16(len(TDEF) + 2 - 1) + TDEF                                  # cb: the operand's size less one
paras = [
    ("Heading one\r", 1, b"", []),
    ("Plain bold italic under text, caf\xe9 \x805.\r", 0, b"", [(6, 10, bytes([85, 1])), (11, 17, bytes([86, 1])), (18, 23, bytes([94, 1])), (24, 28, bytes([93]) + u16(1))]),
    ("Centred paragraph\r", 0, bytes([5, 1]), []),
    ("Indented\r", 0, bytes([17]) + u16(1440) + bytes([21]) + u16(240), []),
    ("A1\x07", 0, bytes([24, 1]), []),
    ("B1\x07", 0, bytes([24, 1]), []),
    ("\x07", 0, bytes([24, 1, 25, 1, 190]) + TDEF, []),
    ("A2\x07", 0, bytes([24, 1]), []),
    ("B2\x07", 0, bytes([24, 1]), []),
    ("\x07", 0, bytes([24, 1, 25, 1, 190]) + TDEF, []),
    ("After the table big.\r", 0, bytes([22]) + u16(120), [(15, 19, bytes([99]) + u16(40))]),
]
text = "".join(p[0] for p in paras).encode('latin-1')
fcmac = FCMIN + len(text)

def fkp(entries, pap):
    """entries: (fc_a, fc_b, data or None); data: a CHPX grpprl, or (istd, grpprl) for a PAPX"""
    page = bytearray(512)
    n = len(entries)
    for i, e in enumerate(entries): page[i * 4:i * 4 + 4] = u32(e[0])
    page[n * 4:n * 4 + 4] = u32(entries[-1][1])
    bxsize = 7 if pap else 1
    top = 511
    for i, e in enumerate(entries):
        if e[2] is None: continue
        if pap:
            istd, g = e[2]
            body = u16(istd) + g
            if len(body) & 1: body += b'\0'
            blob = u8(len(body) // 2) + body
        else:
            blob = u8(len(e[2])) + e[2]
        top -= len(blob)
        top &= ~1
        page[top:top + len(blob)] = blob
        page[(n + 1) * 4 + i * bxsize] = top // 2
    assert (n + 1) * 4 + n * bxsize < top
    page[511] = n
    return bytes(page)

# the runs: plain between the formatted stretches
chp, pap, at = [], [], FCMIN
for t, istd, g, runs in paras:
    pos = 0
    for a, b, s in runs:
        if a > pos: chp.append((at + pos, at + a, None))
        chp.append((at + a, at + b, s)); pos = b
    if pos < len(t): chp.append((at + pos, at + len(t), None))
    pap.append((at, at + len(t), (istd, g)))
    at += len(t)

def stsh():
    stds = []
    def std(sti, sgc, base, cupx, nxt, name, upxs):
        b = u16(sti) + u16(sgc | base << 4) + u16(cupx | nxt << 4) + u16(0)
        b += u8(len(name)) + name.encode('latin-1') + b'\0'
        for u in upxs:
            if len(b) & 1: b += b'\0'
            b += u16(len(u)) + u
        if len(b) & 1: b += b'\0'
        return b
    stds.append(std(0, 1, 0xFFF, 2, 0, "Normal", [u16(0), bytes([99]) + u16(24)]))
    stds.append(std(1, 1, 0, 2, 0, "heading 1", [u16(1) + bytes([21]) + u16(240) + bytes([22]) + u16(60), bytes([85, 1, 99]) + u16(32) + bytes([93]) + u16(1)]))
    for i in range(8): stds.append(b"")
    stds.append(std(65, 2, 0xFFF, 1, 10, "Default Paragraph Font", [b""]))
    stshi = u16(len(stds)) + u16(8) + u16(1) + u16(65) + u16(10) + u16(0) + u16(0)
    out = u16(len(stshi)) + stshi
    for s in stds: out += u16(len(s)) + s
    return out

def ffns():
    out = b""
    for name, ff in (("Times New Roman", 0x16), ("Arial", 0x26)):
        f = u8(ff) + u16(400) + u8(0) + u8(0) + name.encode('latin-1') + b'\0'
        out += u8(len(f)) + f
    return u16(len(out) + 2) + out

ccp = len(text)
doc = bytearray(FCMIN) + text
def pad_to(n):
    global doc
    doc += bytes(n - len(doc))
pad_to((len(doc) + 511) // 512 * 512)
chp_pn = len(doc) // 512; doc += fkp(chp, 0)
pap_pn = len(doc) // 512; doc += fkp(pap, 1)
parts = {}
def put(i, data):
    global doc
    if len(doc) & 1: doc += b'\0'
    parts[i] = (len(doc), len(data)); doc += data
put(1, stsh())
sepx_fc = len(doc) + (len(doc) & 1)
sep = bytes([164]) + u16(12240) + bytes([165]) + u16(15840) + bytes([166]) + u16(1080) + bytes([167]) + u16(1080) + bytes([168]) + u16(1440) + bytes([169]) + u16(1440)
put(99, u16(len(sep)) + sep)
put(6, u32(0) + u32(ccp) + u16(0) + u32(sepx_fc) + u16(0) + u32(0xFFFFFFFF))
put(12, u32(FCMIN) + u32(fcmac) + u16(chp_pn))
put(13, u32(FCMIN) + u32(fcmac) + u16(pap_pn))
put(15, ffns())
put(31, bytes(84))
pad_to(max(len(doc), 4608))
fib = bytearray(doc[:0x200])
struct.pack_into('<HHHHHH', fib, 0, 0xA5DC, 101, 0x6027, 0x0409, 0, 0)
struct.pack_into('<H', fib, 0x0C, 101)
struct.pack_into('<III', fib, 0x18, FCMIN, fcmac, len(doc))
struct.pack_into('<I', fib, 0x34, ccp)
for i, (fc, lcb) in parts.items():
    if i < 99: struct.pack_into('<II', fib, 0x58 + i * 8, fc, lcb)
doc[:0x200] = fib
wd = bytes(doc)

# the compound file: 512-byte sectors, the stream in ordinary sectors (it is over 4096 bytes)
nsec = (len(wd) + 511) // 512
dir_sec, fat_sec = nsec, nsec + 1
fat = [i + 1 for i in range(nsec)]; fat[-1] = 0xFFFFFFFE
fat += [0xFFFFFFFE, 0xFFFFFFFD]
fat += [0xFFFFFFFF] * (128 - len(fat))
def dirent(name, typ, start, size, child=0xFFFFFFFF):
    n = name.encode('utf-16-le') + b'\0\0'
    e = n + bytes(64 - len(n)) + u16(len(n)) + u8(typ) + u8(1) + u32(0xFFFFFFFF) + u32(0xFFFFFFFF) + u32(child)
    e += bytes(16) + u32(0) + bytes(16) + u32(start) + u32(size) + u32(0)
    return e
dirs = dirent("Root Entry", 5, 0xFFFFFFFE, 0, 1) + dirent("WordDocument", 2, 0, len(wd))
dirs += bytes(512 - len(dirs))
hdr = bytes.fromhex('D0CF11E0A1B11AE1') + bytes(16) + u16(0x3E) + u16(3) + u16(0xFFFE) + u16(9) + u16(6) + bytes(6)
hdr += u32(0) + u32(1) + u32(dir_sec) + u32(0) + u32(4096) + u32(0xFFFFFFFE) + u32(0) + u32(0xFFFFFFFE) + u32(0)
hdr += u32(fat_sec) + b'\xff' * (4 * 108)
out = hdr + wd + bytes(nsec * 512 - len(wd)) + dirs + b''.join(u32(v) for v in fat)
open(sys.argv[1], 'wb').write(out)
