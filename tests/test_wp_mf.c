/*
 * test_wp_mf.c - Windows metafiles drawn (core/metafile.c, parity 2026-12-30): an EMF and a WMF
 * written here record by record, drawn, and their pixels looked at where each shape, the text and
 * the bitmap should be; damaged files; and metafiles in a .docx (a DrawingML picture, a VML picture
 * and an OLE object's picture).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "testutil.h"
#include "../core/metafile.h"
#include "../core/image.h"
#include "../core/fonts.h"
#include "../core/zip.h"
#include "../core/docx.h"
#include "../core/keep.h"
#include "../core/oleobj.h"
#include "../core/cfb.h"

static void p16(Buf *b, u32 v) { buf_addc(b, (char)(v & 255)); buf_addc(b, (char)(v >> 8 & 255)); }
static void p32(Buf *b, u32 v) { p16(b, v & 0xFFFF); p16(b, v >> 16); }
/* an EMF record: type, then its words (the size filled in) */
static void rec(Buf *b, u32 type, const u32 *w, int n)
{
  int i;
  p32(b, type); p32(b, 8 + 4 * (u32)n);
  for (i = 0; i < n; i++) p32(b, w[i]);
}
/* the picture's pixel at (x, y): r g b */
static void px(const u8 *rgb, u32 w, u32 x, u32 y, int *r, int *g, int *bl)
{
  const u8 *p = rgb + ((size_t)y * w + x) * 3;
  *r = p[0]; *g = p[1]; *bl = p[2];
}
static int near(const u8 *rgb, u32 w, u32 x, u32 y, int r, int g, int b)
{
  int a, c, e;
  px(rgb, w, x, y, &a, &c, &e);
  return a - r < 40 && r - a < 40 && c - g < 40 && g - c < 40 && e - b < 40 && b - e < 40;
}
/* dark pixels in a box */
static int dark_in(const u8 *rgb, u32 w, u32 x0, u32 y0, u32 x1, u32 y1)
{
  u32 x, y;
  int n = 0;
  for (y = y0; y < y1; y++) for (x = x0; x < x1; x++) { const u8 *p = rgb + ((size_t)y * w + x) * 3; if (p[0] < 100 && p[1] < 100 && p[2] < 100) n++; }
  return n;
}

static u8 *make_emf(size_t *len)
{
  Buf b;
  u32 w[40];
  int i;
  buf_init(&b);
  /* header: bounds, frame 0-10000 (0.01 mm: 100 mm), signature, version, size, records, handles,
     description none, palette none, device 1000 x 1000 pixels over 100 x 100 mm */
  memset(w, 0, sizeof w);
  w[0] = 0; w[1] = 0; w[2] = 999; w[3] = 999; w[4] = 0; w[5] = 0; w[6] = 10000; w[7] = 10000;
  w[8] = 0x464D4520; w[9] = 0x10000; w[10] = 0; w[11] = 0; w[12] = 8; w[13] = 0; w[14] = 0; w[15] = 0;
  w[16] = 1000; w[17] = 1000; w[18] = 100; w[19] = 100;
  rec(&b, 1, w, 20);
  /* a red square, no outline */
  w[0] = 1; w[1] = 0; w[2] = 0x0000FF; w[3] = 0; rec(&b, 39, w, 4);
  w[0] = 1; rec(&b, 37, w, 1);
  w[0] = 0x80000008; rec(&b, 37, w, 1);
  w[0] = 100; w[1] = 100; w[2] = 400; w[3] = 400; rec(&b, 43, w, 4);
  /* a blue ellipse */
  w[0] = 2; w[1] = 0; w[2] = 0xFF0000; w[3] = 0; rec(&b, 39, w, 4);
  w[0] = 2; rec(&b, 37, w, 1);
  w[0] = 500; w[1] = 100; w[2] = 900; w[3] = 500; rec(&b, 42, w, 4);
  /* a blue square with a square hole, alternate filling (16-bit points) */
  w[0] = 1; rec(&b, 19, w, 1);
  {
    static const i16 pts[16] = { 100, 600, 400, 600, 400, 900, 100, 900, 200, 700, 300, 700, 300, 800, 200, 800 };
    p32(&b, 91); p32(&b, 8 + 16 + 8 + 8 + 32);
    for (i = 0; i < 4; i++) p32(&b, 0);
    p32(&b, 2); p32(&b, 8); p32(&b, 4); p32(&b, 4);
    for (i = 0; i < 16; i++) p16(&b, (u16)pts[i]);
  }
  /* text: a font 100 units high, baseline at y 800 */
  {
    static const char *face = "Liberation Sans";
    u32 k;
    p32(&b, 82); p32(&b, 8 + 4 + 92);
    p32(&b, 3); p32(&b, (u32)-100); p32(&b, 0); p32(&b, 0); p32(&b, 0); p32(&b, 400);
    p32(&b, 0);                                         /* italic, underline, strike, charset */
    p32(&b, 0);
    for (k = 0; k < 32; k++) p16(&b, k < strlen(face) ? (u32)face[k] : 0);
  }
  w[0] = 3; rec(&b, 37, w, 1);
  w[0] = 0; rec(&b, 24, w, 1);
  w[0] = 24; rec(&b, 22, w, 1);
  {
    /* EXTTEXTOUTW: bounds, mode, scales, reference, count, string offset, options, rect, dx offset; "HHHH" */
    u32 os = 8 + 16 + 12 + 40;
    p32(&b, 84); p32(&b, os + 8);
    for (i = 0; i < 4; i++) p32(&b, 0);
    p32(&b, 1); p32(&b, 0); p32(&b, 0);
    p32(&b, 500); p32(&b, 800); p32(&b, 4); p32(&b, os); p32(&b, 0);
    for (i = 0; i < 4; i++) p32(&b, 0);
    p32(&b, 0);
    for (i = 0; i < 4; i++) p16(&b, 'H');
  }
  {
    /* STRETCHDIBITS: a 2 x 2 green 24-bit bitmap into 600,850 300 x 100 */
    u32 ob = 8 + 72, obits = ob + 40;
    p32(&b, 81); p32(&b, obits + 16);
    for (i = 0; i < 4; i++) p32(&b, 0);
    p32(&b, 600); p32(&b, 850); p32(&b, 0); p32(&b, 0); p32(&b, 2); p32(&b, 2);
    p32(&b, ob); p32(&b, 40); p32(&b, obits); p32(&b, 16); p32(&b, 0); p32(&b, 0x00CC0020); p32(&b, 300); p32(&b, 100);
    p32(&b, 40); p32(&b, 2); p32(&b, 2); p16(&b, 1); p16(&b, 24); p32(&b, 0); p32(&b, 16); p32(&b, 0); p32(&b, 0); p32(&b, 0); p32(&b, 0);
    for (i = 0; i < 2; i++) { p32(&b, 0x0000FF00u); p32(&b, 0x000000FFu); }   /* (each row: 00 FF 00, 00 FF 00, two bytes of padding) */
  }
  w[0] = 0; w[1] = 0; w[2] = 0; rec(&b, 14, w, 3);
  /* the header's size and record count */
  if (b.data) { u32 n = (u32)b.len; b.data[48] = (char)(n & 255); b.data[49] = (char)(n >> 8 & 255); b.data[50] = (char)(n >> 16); b.data[51] = 0; b.data[52] = 17; }
  *len = b.len;
  return (u8 *)b.data;
}
/* a WMF word record */
static void wrec(Buf *b, u32 fn, const i16 *w, int n)
{
  int i;
  p32(b, 3 + (u32)n); p16(b, fn);
  for (i = 0; i < n; i++) p16(b, (u16)w[i]);
}
static u8 *make_wmf(size_t *len)
{
  Buf b;
  i16 w[16];
  int i;
  u16 sum = 0;
  buf_init(&b);
  /* placeable: 0..1000 at 1000 an inch */
  p32(&b, 0x9AC6CDD7); p16(&b, 0); p16(&b, 0); p16(&b, 0); p16(&b, 1000); p16(&b, 1000); p16(&b, 1000); p32(&b, 0);
  for (i = 0; i < 10; i++) sum ^= (u16)((u8)b.data[i * 2] | (u8)b.data[i * 2 + 1] << 8);
  p16(&b, sum);
  p16(&b, 1); p16(&b, 9); p16(&b, 0x0300); p32(&b, 0); p16(&b, 4); p32(&b, 0); p16(&b, 0);
  w[0] = 0; w[1] = 0; wrec(&b, 0x020B, w, 2);
  w[0] = 1000; w[1] = 1000; wrec(&b, 0x020C, w, 2);
  /* a green brush (slot 0), a rectangle 100..500 */
  w[0] = 0; w[1] = (i16)0xFF00; w[2] = 0; w[3] = 0; wrec(&b, 0x02FC, w, 4);
  w[0] = 0; wrec(&b, 0x012D, w, 1);
  w[0] = 500; w[1] = 500; w[2] = 100; w[3] = 100; wrec(&b, 0x041B, w, 4);
  /* a red pen 20 wide (slot 1), a line across the bottom */
  w[0] = 0; w[1] = 20; w[2] = 0; w[3] = 0x00FF; w[4] = 0; wrec(&b, 0x02FA, w, 5);
  w[0] = 1; wrec(&b, 0x012D, w, 1);
  w[0] = 900; w[1] = 100; wrec(&b, 0x0214, w, 2);
  w[0] = 900; w[1] = 900; wrec(&b, 0x0213, w, 2);
  wrec(&b, 0, w, 0);
  *len = b.len;
  return (u8 *)b.data;
}

static void mf_draw(void)
{
  static FontSet fs;
  size_t n, plen;
  u8 *emf = make_emf(&n), *png, *rgb;
  u32 w, h, iw, ih;
  i32 cx, cy;
  fonts_init(&fs, "fonts");
  ok("metafile: an EMF is one", emf && mf_kind(emf, (u32)n) == MF_EMF);
  ok("metafile: its size from the frame (100 mm)", mf_size(emf, (u32)n, &cx, &cy) && cx == 5669 && cy == 5669);
  png = mf_to_png(emf, (u32)n, &fs, 400, &plen, &w, &h);
  ok("metafile: the EMF drawn as a PNG", png && img_info(png, (u32)plen, &iw, &ih) == IMG_PNG && iw == w && w >= 380 && w <= 400 && h == w);
  if (png && (rgb = img_decode(png, (u32)plen, w, h))) {
    double s = w / 1000.0;
    ok("metafile: the rectangle is red", near(rgb, w, (u32)(250 * s), (u32)(250 * s), 255, 0, 0));
    ok("metafile: outside it white", near(rgb, w, (u32)(450 * s), (u32)(50 * s), 255, 255, 255));
    ok("metafile: the ellipse is blue at its middle", near(rgb, w, (u32)(700 * s), (u32)(300 * s), 0, 0, 255));
    ok("metafile: and not in its box's corner", near(rgb, w, (u32)(520 * s), (u32)(120 * s), 255, 255, 255));
    ok("metafile: alternate filling leaves the hole", near(rgb, w, (u32)(150 * s), (u32)(650 * s), 0, 0, 255) && near(rgb, w, (u32)(250 * s), (u32)(750 * s), 255, 255, 255));
    ok("metafile: the text is drawn on its baseline", dark_in(rgb, w, (u32)(500 * s), (u32)(720 * s), (u32)(800 * s), (u32)(800 * s)) > 50 &&
                                                      !dark_in(rgb, w, (u32)(500 * s), (u32)(805 * s), (u32)(800 * s), (u32)(845 * s)));
    ok("metafile: the bitmap is green in its box", near(rgb, w, (u32)(750 * s), (u32)(900 * s), 0, 255, 0) && near(rgb, w, (u32)(950 * s), (u32)(900 * s), 255, 255, 255));
    free(rgb);
  } else ok("metafile: the EMF's pixels", 0);
  free(png);
  /* without fonts the shapes still come */
  png = mf_to_png(emf, (u32)n, NULL, 200, &plen, &w, &h);
  ok("metafile: drawn without fonts too", png && w <= 200);
  free(png);
  /* damaged: cut short anywhere, and noise; nothing breaks */
  {
    size_t k;
    int bad = 0;
    u8 *c = (u8 *)malloc(n);
    for (k = 0; k < n && c; k += 7) {
      size_t l;
      u32 a, bb;
      u8 *q = mf_to_png(emf, (u32)k, &fs, 100, &l, &a, &bb);
      free(q);
    }
    for (k = 0; k < 300 && c; k++) {
      size_t l, j;
      u32 a, bb;
      u8 *q;
      memcpy(c, emf, n);
      for (j = 0; j < 6; j++) c[88 + (k * 131 + j * 977) % (n - 88)] ^= (u8)(k * 37 + j + 1);
      q = mf_to_png(c, (u32)n, &fs, 100, &l, &a, &bb);
      if (q && img_info(q, (u32)l, &a, &bb) != IMG_PNG) bad++;
      free(q);
    }
    ok("metafile: damaged EMFs draw something or nothing", !bad);
    free(c);
  }
  free(emf);
  emf = make_wmf(&n);
  ok("metafile: a placeable WMF is one, an inch square", emf && mf_kind(emf, (u32)n) == MF_WMF && mf_size(emf, (u32)n, &cx, &cy) && cx == 1440 && cy == 1440);
  png = mf_to_png(emf, (u32)n, &fs, 300, &plen, &w, &h);
  ok("metafile: the WMF drawn (150 dpi at most)", png && w == 150 && h == 150);
  if (png && (rgb = img_decode(png, (u32)plen, w, h))) {
    double s = w / 1000.0;
    ok("metafile: the WMF's rectangle is green", near(rgb, w, (u32)(300 * s), (u32)(300 * s), 0, 255, 0) && near(rgb, w, (u32)(700 * s), (u32)(300 * s), 255, 255, 255));
    ok("metafile: its line red and as thick as its pen", near(rgb, w, (u32)(500 * s), (u32)(900 * s), 255, 0, 0) && near(rgb, w, (u32)(500 * s), (u32)(940 * s), 255, 255, 255));
    free(rgb);
  } else ok("metafile: the WMF's pixels", 0);
  free(png);
  {
    size_t k;
    for (k = 0; k < n; k += 3) { size_t l; u32 a, bb; u8 *q = mf_to_png(emf, (u32)k, &fs, 100, &l, &a, &bb); free(q); }
    ok("metafile: cut WMFs don't break", 1);
  }
  free(emf);
  fonts_free(&fs);
}

/* a .docx with a VML picture (an EMF) and an OLE object (a WMF picture, a file embedded) */
static void mf_docx(void)
{
  static FontSet fs;
  static const char ole[] = "OLE object's own bytes";
  ZipWriter z;
  Buf doc, rels;
  Doc *d = NULL, *d2 = NULL;
  char err[100];
  unsigned lost = 0;
  size_t en, wn;
  u8 *emf = make_emf(&en), *wmf = make_wmf(&wn);
  int ok1 = 0, ok2 = 0;
  fonts_init(&fs, "fonts");
  mf_fonts = &fs;
  buf_init(&doc); buf_init(&rels);
  buf_adds(&doc, "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:v=\"urn:schemas-microsoft-com:vml\" "
                 "xmlns:o=\"urn:schemas-microsoft-com:office:office\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\"><w:body>"
                 "<w:p><w:r><w:t>Pict</w:t></w:r><w:r><w:pict><v:shape id=\"s1\" style=\"width:72pt;height:36pt\"><v:imagedata r:id=\"rId10\" o:title=\"\"/></v:shape></w:pict></w:r></w:p>"
                 "<w:p><w:r><w:object w:dxaOrig=\"1440\" w:dyaOrig=\"1440\"><v:shape id=\"_x0000_i1025\" style=\"width:1in;height:1in\" o:ole=\"\"><v:imagedata r:id=\"rId11\" o:title=\"\"/></v:shape>"
                 "<o:OLEObject Type=\"Embed\" ProgID=\"Package\" ShapeID=\"_x0000_i1025\" DrawAspect=\"Content\" ObjectID=\"_1700000001\" r:id=\"rId12\"/></w:object></w:r></w:p>"
                 "</w:body></w:document>");
  buf_adds(&rels, "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
                  "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/styles\" Target=\"styles.xml\"/>"
                  "<Relationship Id=\"rId10\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image\" Target=\"media/image1.emf\"/>"
                  "<Relationship Id=\"rId11\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image\" Target=\"media/image2.wmf\"/>"
                  "<Relationship Id=\"rId12\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/oleObject\" Target=\"embeddings/oleObject1.bin\"/></Relationships>");
  zip_begin(&z);
  zip_add(&z, "word/document.xml", doc.data, doc.len);
  zip_add(&z, "word/_rels/document.xml.rels", rels.data, rels.len);
  zip_add(&z, "word/styles.xml", "<?xml version=\"1.0\"?><w:styles xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"/>", 104);
  zip_add(&z, "word/media/image1.emf", emf, en);
  zip_add(&z, "word/media/image2.wmf", wmf, wn);
  zip_add(&z, "word/embeddings/oleObject1.bin", ole, sizeof ole);
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&doc); buf_free(&rels);
  ok("metafile docx: a VML picture and an OLE object read", d && d->nimages == 2 && !(lost & LOST_PICTURES));
  ok("metafile docx: the EMF a PNG of the shape's size", d && d->nimages == 2 && d->images[0].type == IMG_PNG && d->images[0].cx == 1440 && d->images[0].cy == 720 && !d->images[0].ole);
  ok("metafile docx: the OLE object's WMF a PNG, its file kept", d && d->nimages == 2 && d->images[1].type == IMG_PNG && d->images[1].cx == 1440 && d->images[1].ole &&
     strstr(d->images[1].ole, "ProgID=\"Package\"") && keep_find(d, "word/embeddings/oleObject1.bin") >= 0);
  if (d && d->nimages == 2) {
    /* the embedded file: the part as it is; a packaged file inside a compound file, under its own name */
    char nm[64];
    size_t fl = 0;
    u8 *fb = ole_file(d, &d->images[1], nm, sizeof nm, &fl);
    int kk = keep_find(d, "word/embeddings/oleObject1.bin");
    ok("embedded file: the part's bytes and name", fb && fl == sizeof ole && !memcmp(fb, ole, fl) && !strcmp(nm, "oleObject1.bin"));
    free(fb);
    ok("embedded file: none for a plain picture", !ole_file(d, &d->images[0], nm, sizeof nm, &fl));
    if (kk >= 0) {
      CfbWriter *cw = cfb_writer();
      Buf nat;
      size_t cl = 0;
      u8 *cf, *old = d->kept[kk].data;
      size_t oldn = d->kept[kk].len;
      buf_init(&nat);
      /* Ole10Native: size, 2, label, path, 0 0 3 0, temporary path, size, data */
      p32(&nat, 0); p16(&nat, 2); buf_adds(&nat, "hello.txt"); buf_addc(&nat, 0); buf_adds(&nat, "C:\\docs\\hello.txt"); buf_addc(&nat, 0);
      p16(&nat, 0); p16(&nat, 3); p32(&nat, 5); buf_adds(&nat, "C:\\t"); buf_addc(&nat, 0); p32(&nat, 5); buf_adds(&nat, "Hello");
      if (cw && cfb_add(cw, "\001Ole10Native", nat.data, nat.len) && (cf = cfb_finish(cw, &cl))) {
        d->kept[kk].data = cf; d->kept[kk].len = cl;
        fb = ole_file(d, &d->images[1], nm, sizeof nm, &fl);
        ok("embedded file: a packaged file comes out whole, named", fb && fl == 5 && !memcmp(fb, "Hello", 5) && !strcmp(nm, "hello.txt"));
        free(fb);
        d->kept[kk].data = old; d->kept[kk].len = oldn;
        free(cf);
      } else ok("embedded file: a compound file made", 0);
      buf_free(&nat);
    }
  }
  if (d) {
    size_t olen = 0;
    u8 *out = docx_save(d, &olen);
    if (out) {
      ZipReader zr;
      if (zip_open(&zr, out, olen)) {
        size_t n = 0, bn = 0;
        char *x = (char *)zip_read(&zr, zip_find(&zr, "word/document.xml"), &n);
        u8 *b = zip_read(&zr, zip_find(&zr, "word/embeddings/oleObject1.bin"), &bn);
        ok1 = x && strstr(x, "<w:object") && strstr(x, "<o:OLEObject") && strstr(x, "id=\"_x0000_i1025\"") && b && bn == sizeof ole && !memcmp(b, ole, bn);
        free(x); free(b);
        zip_close(&zr);
      }
      d2 = docx_load(out, olen, &lost, err, sizeof err);
      ok2 = d2 && d2->nimages == 2 && d2->images[1].ole && strstr(d2->images[1].ole, "ObjectID=\"_1700000001\"") && keep_find(d2, "word/embeddings/oleObject1.bin") >= 0 &&
            d2->images[0].type == IMG_PNG && !d2->images[0].ole;
    }
    free(out);
  }
  ok("metafile docx: saved with the object whole (w:object, o:OLEObject, its file)", ok1);
  ok("metafile docx: read back the same", ok2);
  doc_free(d); doc_free(d2);
  mf_fonts = NULL;
  free(emf); free(wmf);
  fonts_free(&fs);
}

void test_wp_mf(void)
{
  mf_draw();
  mf_docx();
}
