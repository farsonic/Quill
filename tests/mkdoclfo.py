#!/usr/bin/env python3
"""Makes tests/data/doc-lfo.doc: LibreOffice's .doc of a document whose list paragraphs use LFOs 1, 2, 3, 3
(each on a list of its own, as LibreOffice writes them) given what Word writes for two w:nums on one list
and a restart at 5: LFO 2 and 3 on LFO 1's list (lsid), LFO 3 with an LFOLVL starting level 0 at 5.
The new PlfLfo goes after the table stream's end (a sector added if need be; [MS-DOC] 2.9.183).
Usage: mkdoclfo.py IN.doc OUT.doc"""
import struct, sys

data = bytearray(open(sys.argv[1], 'rb').read())
ssz = 1 << struct.unpack_from('<H', data, 30)[0]
nfat = struct.unpack_from('<I', data, 44)[0]
dir0 = struct.unpack_from('<I', data, 48)[0]
cutoff = struct.unpack_from('<I', data, 56)[0]
fat = []
for s in list(struct.unpack_from('<109I', data, 76))[:nfat]:
    fat += struct.unpack_from('<%dI' % (ssz // 4), data, 512 + s * ssz)
def chain(s):
    out = []
    while s < 0xFFFFFFFA and len(out) < 100000:
        out.append(s); s = fat[s]
    return out
entries = {}
for ds in chain(dir0):
    for k in range(ssz // 128):
        off = 512 + ds * ssz + k * 128
        nl = struct.unpack_from('<H', data, off + 64)[0]
        entries[data[off:off + max(nl - 2, 0)].decode('utf-16le')] = off
def stream(name):
    off = entries[name]
    start, size = struct.unpack_from('<II', data, off + 116)
    assert size >= cutoff, name + ' is in the mini stream'
    return off, chain(start), size
woff, wsec, wsize = stream('WordDocument')
def wpos(i): return 512 + wsec[i // ssz] * ssz + i % ssz
def wget(i, n): return bytes(data[wpos(i + k)] for k in range(n))
def wput(i, b):
    for k, x in enumerate(b): data[wpos(i + k)] = x
flags = struct.unpack('<H', wget(10, 2))[0]
toff, tsec, tsize = stream('1Table' if flags & 0x200 else '0Table')
def tpos(i): return 512 + tsec[i // ssz] * ssz + i % ssz
def tget(i, n): return bytes(data[tpos(i + k)] for k in range(n))
fc, lcb = struct.unpack('<II', wget(154 + 74 * 8, 8))
old = tget(fc, lcb)
n = struct.unpack_from('<I', old, 0)[0]
assert n >= 3
lfos = [bytearray(old[4 + i * 16: 20 + i * 16]) for i in range(n)]
lsid1 = struct.unpack_from('<I', lfos[0], 0)[0]
struct.pack_into('<I', lfos[1], 0, lsid1)
struct.pack_into('<I', lfos[2], 0, lsid1)
lfos[2][12] = 1                                   # clfolvl
new = struct.pack('<I', n) + b''.join(lfos)
for i in range(n):
    new += b'\xff\xff\xff\xff'                    # the LFOData's cp
    if i == 2:
        new += struct.pack('<iI', 5, 0x10)        # iStartAt 5, level 0, fStartAt
if tsize + len(new) > len(tsec) * ssz:
    # one more sector for the table stream, at the end of the file (its FAT entry must be free)
    ns = (len(data) - 512) // ssz
    fatsecs = list(struct.unpack_from('<109I', data, 76))[:nfat]
    assert ns < len(fat) and fat[ns] == 0xFFFFFFFF, 'no free FAT entry'
    def setfat(i, v):
        struct.pack_into('<I', data, 512 + fatsecs[i // (ssz // 4)] * ssz + (i % (ssz // 4)) * 4, v)
        fat[i] = v
    setfat(tsec[-1], ns); setfat(ns, 0xFFFFFFFE)
    data += bytes(ssz)
    tsec.append(ns)
assert tsize + len(new) <= len(tsec) * ssz
for i, b in enumerate(new):
    data[tpos(tsize + i)] = b
struct.pack_into('<I', data, toff + 120, tsize + len(new))
wput(154 + 74 * 8, struct.pack('<II', tsize, len(new)))
open(sys.argv[2], 'wb').write(data)
