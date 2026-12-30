#!/usr/bin/env python3
"""Makes tests/data/doc-dates.doc: LibreOffice's .doc of a document with two dated comments
(LibreOffice doesn't write comments' dates into .doc files) given the ATRDPost10 records Word
writes (FibRgFcLcb2002's fcAtrdExtra, [MS-DOC] 2.9.11): appended to the table stream in its last
sector's slack. Usage: mkdocdates.py IN.doc OUT.doc"""
import struct, sys

def dttm(y, mo, d, h, mi, wdy):
    return mi | h << 6 | d << 11 | mo << 16 | (y - 1900) << 20 | wdy << 29

data = bytearray(open(sys.argv[1], 'rb').read())
ssz = 1 << struct.unpack_from('<H', data, 30)[0]
nfat = struct.unpack_from('<I', data, 44)[0]
dir0 = struct.unpack_from('<I', data, 48)[0]
cutoff = struct.unpack_from('<I', data, 56)[0]
difat = list(struct.unpack_from('<109I', data, 76))[:nfat]
fat = []
for s in difat:
    fat += struct.unpack_from('<%dI' % (ssz // 4), data, 512 + s * ssz)
def chain(s):
    out = []
    while s < 0xFFFFFFFA and len(out) < 100000:
        out.append(s); s = fat[s]
    return out
dirsecs = chain(dir0)
entries = {}
for ds in dirsecs:
    for k in range(ssz // 128):
        off = 512 + ds * ssz + k * 128
        nl = struct.unpack_from('<H', data, off + 64)[0]
        name = data[off:off + max(nl - 2, 0)].decode('utf-16le')
        entries[name] = off
def stream(name):
    off = entries[name]
    start, size = struct.unpack_from('<II', data, off + 116)
    assert size >= cutoff, name + ' is in the mini stream'
    return off, chain(start), size
woff, wsec, wsize = stream('WordDocument')
def wpos(i): return 512 + wsec[i // ssz] * ssz + i % ssz
flags = struct.unpack_from('<H', data, wpos(10))[0]
tname = '1Table' if flags & 0x200 else '0Table'
toff, tsec, tsize = stream(tname)
recs = b''
for (y, mo, d, h, mi, w) in ((2026, 3, 4, 10, 30, 3), (2025, 11, 20, 8, 5, 4)):
    recs += struct.pack('<IHIII', dttm(y, mo, d, h, mi, w), 0, 0, 0, 0)
assert len(recs) == 36
assert tsize + len(recs) <= len(tsec) * ssz, 'no room in the last sector'
for i, b in enumerate(recs):
    p = tsize + i
    data[512 + tsec[p // ssz] * ssz + p % ssz] = b
struct.pack_into('<I', data, toff + 120, tsize + len(recs))
fcpos = 154 + 97 * 8
for i, b in enumerate(struct.pack('<II', tsize, len(recs))):
    data[wpos(fcpos + i)] = b
open(sys.argv[2], 'wb').write(data)
