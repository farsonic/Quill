/*
 * metafile.h - Windows metafiles (WMF and EMF) drawn as pictures (parity 2026-12-30).
 *
 * Word documents carry pictures as WMF or EMF: clip art, charts and equations pasted from other
 * programs, and the picture every OLE object (w:object) shows. Quill reads the drawing records -
 * lines, polygons, Bezier curves, rectangles, ellipses, arcs and pies, paths, text with its fonts,
 * bitmaps (DIBs), clipping boxes, the window, viewport and world transforms, SaveDC/RestoreDC - and
 * turns them into a page content stream that core/raster.c draws; the pixels are kept as a PNG, so
 * the picture shows on screen, in PDFs and in files written like any other. EMF+ records (in
 * EMF+ "dual" files) are passed over for the plain EMF records Word puts beside them; an EMF+ only
 * file, raster operations other than copying, regions and EMF+ gradients aren't drawn.
 * Integer arithmetic only (no floating point): XFORM's floats are read bit by bit.
 */
#ifndef QUILL_METAFILE_H
#define QUILL_METAFILE_H

#include "util.h"
#include "fonts.h"

enum { MF_NONE, MF_WMF, MF_EMF };
/* what the bytes are: MF_WMF (placeable or not), MF_EMF, MF_NONE */
int mf_kind(const u8 *d, u32 n);
/* the picture's size as the file gives it, twips (0 if it gives none) */
int mf_size(const u8 *d, u32 n, i32 *cx, i32 *cy);
/* drawn as a PNG, its longer side at most maxpx pixels (and at most 150 dpi), text in fs's fonts
   (none drawn if fs is NULL); malloc'd, *len its length, *pw x *ph pixels; NULL if out of memory,
   damaged, or nothing in it could be drawn */
u8 *mf_to_png(const u8 *d, u32 n, FontSet *fs, u32 maxpx, size_t *len, u32 *pw, u32 *ph);
/* for the readers: a metafile (data, *len, malloc'd) made a PNG in its place (data freed) and its
   size, twips, put in *cx and *cy where they are 0 or less (either may be NULL); anything else is
   returned as it came. On failure (damaged, out of memory) the metafile is returned unchanged */
u8 *mf_convert(u8 *data, u32 *len, i32 *cx, i32 *cy);
/* a DIB (BITMAPINFOHEADER or BITMAPCOREHEADER, colours, bits: RTF's \dibitmap, a packed DIB) as a
   .bmp file; malloc'd, NULL if it isn't one */
u8 *mf_dib_bmp(const u8 *dib, u32 n, u32 *len);
/* the font set the readers draw metafiles' text with (set by the front end and by tests; NULL: none) */
extern FontSet *mf_fonts;

#endif
