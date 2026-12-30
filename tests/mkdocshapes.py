#!/usr/bin/env python3
"""Makes tests/data/doc-shapes.doc from LibreOffice's .doc of a document with drawn shapes (made from
tests/mkdocshapes.c's .docx). LibreOffice writes an ellipse or a diamond as custom geometry worked out from
formulas (msosptNil with pGuides); Word writes the shape's own type (msosptEllipse 3, msosptDiamond 4) in
its FSP record's instance, so the shapes given are set to those, as Word would have written them.
Usage: mkdocshapes.py IN.doc OUT.doc SPID=TYPE ..."""
import struct, sys
data = bytearray(open(sys.argv[1], 'rb').read())
for arg in sys.argv[3:]:
    spid, spt = (int(x) for x in arg.split('='))
    i = data.find(struct.pack('<HHII', 0xFFF2, 0xF00A, 8, spid))
    assert i >= 0, 'no shape %d drawn with custom geometry' % spid
    struct.pack_into('<H', data, i, (spt << 4) | 2)
open(sys.argv[2], 'wb').write(data)
