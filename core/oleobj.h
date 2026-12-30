/*
 * oleobj.h - an OLE object's embedded file (parity 2026-12-30: Save Embedded File As).
 *
 * A .docx keeps an OLE object (w:object) as a picture and a part with its data (core/docx.c reads
 * both; the o:OLEObject element is in Image.ole, the part among the kept parts, core/keep.h). The
 * part is an Office document of its own (an embedded workbook, .xlsx: saved as it is), or an OLE
 * compound file (oleObject1.bin): a packaged file (its Ole10Native stream: the file, under its own
 * name), an Office 2007 document inside (its Package stream), or anything else (saved whole).
 */
#ifndef QUILL_OLEOBJ_H
#define QUILL_OLEOBJ_H

#include "doc.h"

/* the file of object im (in d): malloc'd, *len its length, name a file name for it (UTF-8, no
   folder); NULL if im isn't an OLE object or its part isn't kept */
u8 *ole_file(const Doc *d, const Image *im, char *name, size_t cap, size_t *len);
/* the object's ProgID ("Excel.Sheet.12", "Package"), "" if none */
void ole_progid(const Image *im, char *out, size_t cap);

#endif
