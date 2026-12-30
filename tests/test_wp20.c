/* test_wp20.c - the native tests of WP20 Draw tab and drawing canvas (docs/wordcraft-gap.md); this file belongs
   to that package. Checks with ok() (tests/testutil.h); coretest.c's main() calls test_wp20() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/ink.h"
#include "../core/zip.h"
#include "../core/objfx.h"
#include "../core/keep.h"
#include "../core/layout.h"
#include "../core/pdf.h"

/* ---- strokes made up for the recogniser (twips) */
static u32 seg(i32 *p, u32 n, i32 ax, i32 ay, i32 bx, i32 by, int steps, int wobble)
{
  int i;
  for (i = 0; i < steps; i++) {
    p[2 * n] = ax + (bx - ax) * i / steps + (wobble && i ? ((i * 7) % 5 - 2) * wobble : 0);
    p[2 * n + 1] = ay + (by - ay) * i / steps + (wobble && i ? ((i * 3) % 5 - 2) * wobble : 0);
    n++;
  }
  return n;
}
static u32 poly(i32 *p, const i32 *c, int k, int steps, int wobble)
{
  u32 n = 0;
  int i;
  for (i = 0; i < k; i++) n = seg(p, n, c[2 * i], c[2 * i + 1], c[2 * ((i + 1) % k)], c[2 * ((i + 1) % k) + 1], steps, wobble);
  p[2 * n] = c[0]; p[2 * n + 1] = c[1];
  return n + 1;
}
static void recogniser(void)
{
  static i32 p[2 * 2000];
  InkShape r;
  u32 n, i;
  /* a line, a little wobbly, going up to the right */
  n = seg(p, 0, 1000, 3000, 4000, 1000, 40, 4);
  p[2 * n] = 4000; p[2 * n + 1] = 1000; n++;
  ok("ink2shape: a line", ink_recognise(p, n, &r) && r.shape == SH_LINE && r.flip == 2 && r.w > 2900 && r.h > 1900);
  /* a level line snaps level */
  n = seg(p, 0, 1000, 2000, 5000, 2150, 40, 3);
  p[2 * n] = 5000; p[2 * n + 1] = 2150; n++;
  ok("ink2shape: a level line", ink_recognise(p, n, &r) && r.shape == SH_LINE && r.h == 0);
  /* an arrow: shaft left to right, then a barb up and back, a barb down */
  n = seg(p, 0, 1000, 2000, 5000, 2000, 40, 2);
  n = seg(p, n, 5000, 2000, 4400, 1500, 8, 0);
  n = seg(p, n, 4400, 1500, 5000, 2000, 8, 0);
  n = seg(p, n, 5000, 2000, 4400, 2500, 8, 0);
  p[2 * n] = 4400; p[2 * n + 1] = 2500; n++;
  ok("ink2shape: an arrow", ink_recognise(p, n, &r) && r.shape == SH_ARROW && r.flip == 0 && r.w == 4000);
  /* the same drawn head first and pointing left */
  for (i = 0; i < n / 2; i++) { i32 t0 = p[2 * i], t1 = p[2 * i + 1]; p[2 * i] = p[2 * (n - 1 - i)]; p[2 * i + 1] = p[2 * (n - 1 - i) + 1]; p[2 * (n - 1 - i)] = t0; p[2 * (n - 1 - i) + 1] = t1; }
  for (i = 0; i < n; i++) p[2 * i] = 6000 - p[2 * i];
  ok("ink2shape: an arrow drawn head first, pointing left", ink_recognise(p, n, &r) && r.shape == SH_ARROW && (r.flip & 1));
  {
    static const i32 rect[] = { 1000, 1000, 5000, 1000, 5000, 3000, 1000, 3000 };
    static const i32 tri[] = { 3000, 1000, 5000, 4000, 1000, 4000 };
    static const i32 rt[] = { 1000, 1000, 1000, 4000, 4000, 4000 };
    static const i32 dia[] = { 3000, 1000, 5000, 2500, 3000, 4000, 1000, 2500 };
    static const i32 pent[] = { 3000, 1000, 5000, 2400, 4200, 4500, 1800, 4500, 1000, 2400 };
    static const i32 skew[] = { 1000, 1000, 5000, 1800, 2000, 4000 };
    n = poly(p, rect, 4, 20, 5);
    ok("ink2shape: a rectangle", ink_recognise(p, n, &r) && r.shape == SH_RECT && r.w > 3800 && r.h > 1800);
    n = poly(p, tri, 3, 20, 5);
    ok("ink2shape: a triangle", ink_recognise(p, n, &r) && r.shape == SH_TRIANGLE && r.flip == 0);
    n = poly(p, rt, 3, 20, 5);
    ok("ink2shape: a right triangle", ink_recognise(p, n, &r) && r.shape == SH_RTRIANGLE && r.flip == 0);
    n = poly(p, dia, 4, 20, 5);
    ok("ink2shape: a diamond", ink_recognise(p, n, &r) && r.shape == SH_DIAMOND);
    n = poly(p, pent, 5, 20, 5);
    ok("ink2shape: a pentagon is a freeform polygon", ink_recognise(p, n, &r) && r.shape == SH_FREEFORM && r.npoly == 5);
    n = poly(p, skew, 3, 20, 5);
    ok("ink2shape: a lopsided triangle is a freeform", ink_recognise(p, n, &r) && r.shape == SH_FREEFORM && r.npoly == 3);
  }
  /* an ellipse, nearly a circle: a circle */
  for (n = 0; n < 72; n++) { p[2 * n] = 3000 + (i32)((long)1500 * icos((int)n * 50) / TRIG_ONE) + (int)(n % 3) * 6; p[2 * n + 1] = 3000 + (i32)((long)1450 * isin((int)n * 50) / TRIG_ONE); }
  p[2 * n] = p[0]; p[2 * n + 1] = p[1]; n++;
  ok("ink2shape: a circle", ink_recognise(p, n, &r) && r.shape == SH_ELLIPSE && r.w == r.h);
  /* a scribble: nothing */
  for (n = 0; n < 60; n++) { p[2 * n] = 1000 + (i32)(n * 60); p[2 * n + 1] = 1000 + (n & 1 ? 800 : 0) + (i32)((n * 37) % 300); }
  ok("ink2shape: a scribble stays ink", !ink_recognise(p, n, &r));
  /* a tick: too small */
  n = seg(p, 0, 1000, 1000, 1060, 1050, 5, 0);
  ok("ink2shape: a tick stays ink", !ink_recognise(p, n, &r));
}
/* smoothing, making a stroke, hitting, rubbing out, the lasso */
static void strokes(void)
{
  static i32 p[2 * 400], q[2 * 400];
  u32 n, m;
  Image im, out;
  i32 x, y, dx, dy;
  int hit;
  Freeform *f;
  n = seg(p, 0, 1000, 1000, 5000, 1000, 200, 6);
  p[2 * n] = 5000; p[2 * n + 1] = 1000; n++;
  m = ink_smooth(p, n, q, 400, 8);
  ok("smooth: fewer points", m >= 2 && m < n);
  ok("smooth: the ends kept", q[0] == 1000 && q[1] == 1000 && q[2 * m - 2] == 5000 && q[2 * m - 1] == 1000);
  {
    int calm = 1;
    u32 i;
    for (i = 0; i < m; i++) if (q[2 * i + 1] < 990 || q[2 * i + 1] > 1010) calm = 0;
    ok("smooth: the jitter gone", calm);
  }
  { i32 dot[4]; ok("smooth: a dot is two points", ink_smooth(p, 1, dot, 2, 8) == 2); }
  ok("ink_make", ink_make(&im, INK_PEN, 0xC00000, 12, q, m, &x, &y) && im.ff && im.ff->tool == INK_PEN && im.shape == SH_FREEFORM &&
                 im.kind == OBJ_SHAPE && im.wrap == WRAP_FRONT && im.lwidth == 12 && im.lcolor == 0xC00000 && x < 1000 && x > 960 && im.cx > 4000);
  ok("ff_hit: on the stroke", ff_hit(&im, 1000 - x + 2000, 1000 - y + 5, 20));
  ok("ff_hit: off it", !ff_hit(&im, 1000 - x + 2000, 1000 - y + 300, 20));
  f = ff_erase(&im, 1000 - x + 2000, 1000 - y, 200, &hit);
  ok("ff_erase: split in two", hit && f && f->np == 2);
  ff_unref(f);
  f = ff_erase(&im, 1000 - x + 2000, 1000 - y + 2000, 200, &hit);
  ok("ff_erase: a miss leaves it whole", !hit && f && f->np == 1);
  ff_unref(f);
  {
    i32 loop[] = { 500, 500, 6000, 500, 6000, 1500, 500, 1500 }, small[] = { 500, 500, 2000, 500, 2000, 1500, 500, 1500 };
    ok("lasso: round the stroke", ink_in_lasso(&im, x, y, loop, 4));
    ok("lasso: round a bit of it", !ink_in_lasso(&im, x, y, small, 4));
  }
  {
    Image c;
    ok("copies share the paths", img_clone(&c, &im, 0) && c.ff == im.ff && im.ff->refs == 2);
    img_release(&c);
    ok("released: one left", im.ff->refs == 1);
  }
  /* Ink to Shape on the object: a line where it was drawn */
  ok("ink_to_shape: a line", ink_to_shape(&im, &out, &dx, &dy) && out.kind == OBJ_SHAPE && out.shape == SH_LINE && !out.ff && out.lcolor == 0xC00000 && out.lwidth == 12);
  img_release(&out);
  img_release(&im);
  /* a highlighter's stroke goes behind the text */
  ok("highlighter behind", ink_make(&im, INK_HIGHLIGHTER, 0xFFFF00, 96, q, m, &x, &y) && im.wrap == WRAP_BEHIND && im.ff->alpha == 50);
  img_release(&im);
}
/* a document with one paragraph holding object im (floating on the page) */
static Doc *doc_with(Image *im)
{
  Doc *d = doc_new();
  Pos at = { 0, 0 };
  char t[8];
  int k;
  if (!d) return NULL;
  doc_insert(d, &at, "Ink here.", 9, &d->p[0]->r[0].f);
  im->hrel = POS_PAGE; im->vrel = POS_PAGE; im->x = 2000; im->y = 3000;
  k = doc_add_object(d, im);
  pic_utf8(t, k);
  at.para = 0; at.off = 0;
  doc_insert(d, &at, t, 4, &d->p[0]->r[0].f);
  return d;
}
static const Image *first_obj(Doc *d)
{
  u32 i;
  for (i = 0; i < d->np; i++) { const char *t = d->p[i]->t; u32 k; for (k = 0; k + 4 <= d->p[i]->len; k++) if (IS_PIC(t + k)) return &d->images[pic_index(t + k)]; }
  return NULL;
}
extern Doc *wp9_mini_docx(const char *body, const char *styles);
extern char *wp9_saved_xml(Doc *d, const char *part);
static const char *const NS = "xmlns:wp=\"http://schemas.openxmlformats.org/drawingml/2006/wordprocessingDrawing\" xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" "
  "xmlns:wps=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\" xmlns:wpc=\"http://schemas.microsoft.com/office/word/2010/wordprocessingCanvas\" "
  "xmlns:wpg=\"http://schemas.microsoft.com/office/word/2010/wordprocessingGroup\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" "
  "xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\"";
static void docx_ink(void)
{
  static i32 p[2 * 200];
  Image im;
  i32 x, y;
  u32 n;
  Doc *d, *b;
  const Image *o;
  char *xml;
  unsigned lost = 0;
  n = seg(p, 0, 1000, 1000, 3000, 2000, 30, 0);
  ink_make(&im, INK_PENCIL, 0x404040, 8, p, n, &x, &y);
  im.ff->order = 7;
  d = doc_with(&im);
  img_release(&im);
  xml = wp9_saved_xml(d, "word/document.xml");
  ok("ink saved: wps with custGeom", xml && strstr(xml, "<a:custGeom>") && strstr(xml, "name=\"Ink Pencil ") && strstr(xml, "#7\"") && strstr(xml, "cap=\"rnd\""));
  free(xml);
  b = docx_again(d, &lost);
  o = b ? first_obj(b) : NULL;
  ok("ink read back", o && o->kind == OBJ_SHAPE && o->shape == SH_FREEFORM && o->ff && o->ff->tool == INK_PENCIL && o->ff->order == 7 &&
                      o->ff->np == 1 && o->ff->p[0].n == n && o->lcolor == 0x404040 && o->lwidth == 8 && !lost);
  ok("ink read back: its place", o && o->x == 2000 && o->y == 3000 && o->hrel == POS_PAGE);
  ok("next order", b && ink_next_order(b) == 8);
  {
    /* drawn into a PDF */
    Layout *L = b ? lay_new(b, &fs) : NULL;
    size_t len = 0;
    u8 *pdf;
    if (L) lay_update(L);
    pdf = L ? pdf_export(L, &len) : NULL;
    ok("ink in a PDF", pdf != NULL && len > 100);
    free(pdf);
    if (L) lay_free(L);
  }
  if (b) doc_free(b);
  doc_free(d);
  /* Word's freeform: curves, two paths, its own space */
  {
    Buf body;
    buf_init(&body);
    buf_printf(&body, "<w:p><w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
               "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"1270000\" cy=\"635000\"/><wp:wrapNone/><wp:docPr id=\"1\" name=\"Freeform 1\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"635000\"/></a:xfrm>"
               "<a:custGeom><a:avLst/><a:gdLst/><a:ahLst/><a:cxnLst/><a:rect l=\"l\" t=\"t\" r=\"r\" b=\"b\"/><a:pathLst><a:path w=\"200\" h=\"100\"><a:moveTo><a:pt x=\"0\" y=\"100\"/></a:moveTo>"
               "<a:cubicBezTo><a:pt x=\"50\" y=\"0\"/><a:pt x=\"150\" y=\"0\"/><a:pt x=\"200\" y=\"100\"/></a:cubicBezTo><a:close/></a:path>"
               "<a:path w=\"20\" h=\"10\" fill=\"none\"><a:moveTo><a:pt x=\"0\" y=\"0\"/></a:moveTo><a:lnTo><a:pt x=\"w\" y=\"h\"/></a:lnTo></a:path></a:pathLst></a:custGeom>"
               "<a:solidFill><a:srgbClr val=\"FF0000\"/></a:solidFill><a:ln w=\"12700\"><a:solidFill><a:srgbClr val=\"0000FF\"/></a:solidFill></a:ln></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
               "</wp:anchor></w:drawing></w:r></w:p>", NS);
    d = wp9_mini_docx(body.data, NULL);
    buf_free(&body);
    o = d ? first_obj(d) : NULL;
    ok("Word's freeform read", o && o->shape == SH_FREEFORM && o->ff && o->ff->tool == INK_NONE && o->ff->np == 2 && o->ff->p[0].closed && !o->ff->p[1].closed &&
                               o->ff->p[0].n == 9 && o->fill == 0xFF0000 && o->lcolor == 0x0000FF);
    if (o && o->ff) {
      i32 u, v;
      ff_point(o->ff, o->cx, o->cy, 1, 1, &u, &v);
      ok("Word's freeform: each path's own space", u == o->cx && v == o->cy);
    }
    xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
    ok("Word's freeform written back", xml && strstr(xml, "<a:custGeom>") && strstr(xml, "<a:close/>") && strstr(xml, "FF0000") && strstr(xml, "name=\"Freeform "));
    free(xml);
    if (d) doc_free(d);
  }
}
/* (parity 2026-12-30) inserting elbow and curved connectors, with and without an arrowhead */
static void insert_connectors(void)
{
  int k;
  for (k = SHX_CONN_ELBOW; k <= SHX_CONN_CURVEDARROW; k++) {
    Doc *d = doc_new();
    int i = d ? doc_add_shape(d, k, 2880, 1440) : -1;
    const Image *o = i >= 0 ? &d->images[i] : NULL;
    int arrow = k == SHX_CONN_ELBOWARROW || k == SHX_CONN_CURVEDARROW;
    char *xml = NULL;
    i32 ah[4 * AE_MAXPTS];
    int np[2];
    ok("connector inserted as a freeform", o && o->shape == SH_FREEFORM && o->ff && o->ff->np == 1 && !o->ff->p[0].closed && o->fill == COLOR_AUTO
       && o->ff->p[0].n == (k >= SHX_CONN_CURVED ? 17u : 4u));
    ok("connector's arrowhead", o && shape_ends(o, o->cx, o->cy, 20, ah, np) == arrow);
    if (o) {
      char t[8];
      Pos at = doc_start(d);
      pic_utf8(t, i);
      doc_insert(d, &at, t, 4, NULL);
      xml = wp9_saved_xml(d, "word/document.xml");
    }
    ok("connector written", xml && strstr(xml, "<a:custGeom>") && (strstr(xml, "<a:tailEnd type=\"triangle\"/>") != NULL) == arrow);
    free(xml);
    if (d) doc_free(d);
  }
}
/* (parity 2026-12-30) presets with lines inside them, and open ones: read, drawn, written back */
/* (parity 2026-12-30) the curved and circular arrows, sun, bracket pairs, ribbons, scrolls and funnel: read, drawn inside a wide and a tall box, written back */
static void preset_more(void)
{
  static const char *const prst[19] = { "curvedRightArrow", "curvedLeftArrow", "curvedUpArrow", "curvedDownArrow", "circularArrow", "leftCircularArrow",
    "leftRightCircularArrow", "swooshArrow", "sun", "bracketPair", "bracePair", "ribbon", "ribbon2", "ellipseRibbon", "ellipseRibbon2", "leftRightRibbon",
    "verticalScroll", "horizontalScroll", "funnel" };
  int k, read = 0, inside = 0, back = 0, pass;
  for (pass = 0; pass < 2; pass++)
  for (k = 0; k < 19; k++) {
    Buf body;
    Doc *d;
    const Image *o;
    char *xml, want_s[64];
    long cx = pass ? 700000 : 1600000, cy = pass ? 1500000 : 800000;
    buf_init(&body);
    buf_printf(&body, "<w:p><w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
               "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"%ld\" cy=\"%ld\"/><wp:wrapNone/><wp:docPr id=\"1\" name=\"Shape 1\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"%ld\" cy=\"%ld\"/></a:xfrm>"
               "<a:prstGeom prst=\"%s\"><a:avLst/></a:prstGeom><a:solidFill><a:srgbClr val=\"FFFF00\"/></a:solidFill></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
               "</wp:anchor></w:drawing></w:r></w:p>", NS, cx, cy, cx, cy, prst[k]);
    d = wp9_mini_docx(body.data, NULL);
    buf_free(&body);
    o = d ? first_obj(d) : NULL;
    if (o && o->shape >= SHX_CURVEDR && o->shape <= SHX_FUNNEL && !strcmp(shapex_prst(o->shape), prst[k])) {
      i32 xy[2 * SHAPE_MAXPTS], sg[4 * SHAPE_MAXSEGS];
      int closed, in = 1, i;
      u32 n = shape_points_im(o, o->shape, o->cx, o->cy, xy, SHAPE_MAXPTS, &closed), ns = shape_inner_im(o, o->shape, o->cx, o->cy, sg, SHAPE_MAXSEGS);
      read++;
      for (i = 0; i < (int)n; i++) if (xy[2 * i] < -1 || xy[2 * i] > o->cx + 1 || xy[2 * i + 1] < -1 || xy[2 * i + 1] > o->cy + 1) in = 0;
      for (i = 0; i < (int)ns * 2; i++) if (sg[2 * i] < -1 || sg[2 * i] > o->cx + 1 || sg[2 * i + 1] < -1 || sg[2 * i + 1] > o->cy + 1) in = 0;
      if (n >= 6 && n < SHAPE_MAXPTS && in) inside++;
      else printf("  %s (%s box): %u points, inside %d\n", prst[k], pass ? "tall" : "wide", (unsigned)n, in);
    }
    xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
    snprintf(want_s, sizeof want_s, "prst=\"%s\"", prst[k]);
    if (xml && strstr(xml, want_s)) back++;
    free(xml);
    doc_free(d);
  }
  ok("19 more presets read as their own shapes", read == 38);
  ok("19 more presets drawn inside their boxes, wide and tall", inside == 38);
  ok("19 more presets written back by name", back == 38);
}
static void preset_inner(void)
{
  static const char *const prst[6] = { "cube", "can", "smileyFace", "leftBrace", "donut", "flowChartSummingJunction" };
  static const int want[6] = { SHX_CUBE, SHX_CAN, SHX_SMILEY, SHX_LBRACE, SHX_DONUT, SHX_FC_SUMMING };
  int k;
  for (k = 0; k < 6; k++) {
    Buf body;
    Doc *d;
    const Image *o;
    char *xml, what[80];
    buf_init(&body);
    buf_printf(&body, "<w:p><w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
               "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"1270000\" cy=\"1270000\"/><wp:wrapNone/><wp:docPr id=\"1\" name=\"Shape 1\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"1270000\"/></a:xfrm>"
               "<a:prstGeom prst=\"%s\"><a:avLst/></a:prstGeom><a:solidFill><a:srgbClr val=\"FFFF00\"/></a:solidFill><a:ln w=\"12700\"><a:solidFill><a:srgbClr val=\"000000\"/></a:solidFill></a:ln></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
               "</wp:anchor></w:drawing></w:r></w:p>", NS, prst[k]);
    d = wp9_mini_docx(body.data, NULL);
    buf_free(&body);
    o = d ? first_obj(d) : NULL;
    snprintf(what, sizeof what, "preset %s read", prst[k]);
    ok(what, o && o->shape == want[k]);
    if (o) {
      i32 xy[2 * SHAPE_MAXPTS], sg[4 * SHAPE_MAXSEGS];
      int closed, inside = 1, i;
      u32 n = shape_points_im(o, o->shape, o->cx, o->cy, xy, SHAPE_MAXPTS, &closed), ns = shape_inner_im(o, o->shape, o->cx, o->cy, sg, SHAPE_MAXSEGS);
      for (i = 0; i < (int)n; i++) if (xy[2 * i] < -1 || xy[2 * i] > o->cx + 1 || xy[2 * i + 1] < -1 || xy[2 * i + 1] > o->cy + 1) inside = 0;
      for (i = 0; i < (int)ns * 2; i++) if (sg[2 * i] < -1 || sg[2 * i] > o->cx + 1 || sg[2 * i + 1] < -1 || sg[2 * i + 1] > o->cy + 1) inside = 0;
      snprintf(what, sizeof what, "preset %s drawn inside its box", prst[k]);
      ok(what, n >= 4 && inside && (k == 3 ? !closed && ns == 0 : closed) && (k == 0 ? ns == 3 : k == 1 ? ns == 16 : k == 2 ? ns == 24 : k == 5 ? ns == 2 : 1));
    }
    xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
    snprintf(what, sizeof what, "preset %s written back", prst[k]);
    {
      char want_s[64];
      snprintf(want_s, sizeof want_s, "prst=\"%s\"", prst[k]);
      ok(what, xml && strstr(xml, want_s));
    }
    if (k == 0 && d) {
      size_t pn = 0, q;
      Layout *L = lay_new(d, &fs);
      u8 *pdf = L ? pdf_export(L, &pn) : NULL, *buf = (u8 *)malloc((1 << 20) + 1);
      int edges = 0;
      for (q = 0; pdf && buf && q + 20 < pn; q++)
        if (!memcmp(pdf + q, "stream\n", 7) && q >= 3 && pdf[q - 1] != 'd') {
          long m = zinflate(pdf + q + 9, pn - q - 9, buf, 1 << 20);
          if (m > 0) { buf[m] = 0; if (strstr((char *)buf, " l S\n")) edges = 1; }
        }
      ok("cube's edges in the PDF", edges);
      free(buf);
      free(pdf);
      if (L) lay_free(L);
    }
    free(xml);
    if (d) doc_free(d);
  }
}
/* (parity 2026-12-30) presets' adjustments (a:avLst): read, drawn where the handles put them, written back */
static void preset_adjust(void)
{
  static const char *const kinds[3] = { "roundRect\"><a:avLst><a:gd name=\"adj\" fmla=\"val 50000\"/>", "wedgeRectCallout\"><a:avLst><a:gd name=\"adj1\" fmla=\"val 70000\"/><a:gd name=\"adj2\" fmla=\"val -10000\"/>",
                                        "rightArrow\"><a:avLst><a:gd name=\"adj1\" fmla=\"val 20000\"/><a:gd name=\"adj2\" fmla=\"val 50000\"/>" };
  int k;
  for (k = 0; k < 3; k++) {
    Buf body;
    Doc *d;
    const Image *o;
    char *xml;
    buf_init(&body);
    buf_printf(&body, "<w:p><w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
               "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"1270000\" cy=\"635000\"/><wp:wrapNone/><wp:docPr id=\"1\" name=\"Shape 1\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"635000\"/></a:xfrm>"
               "<a:prstGeom prst=\"%s</a:avLst></a:prstGeom><a:solidFill><a:srgbClr val=\"00FF00\"/></a:solidFill></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
               "</wp:anchor></w:drawing></w:r></w:p>", NS, kinds[k]);
    d = wp9_mini_docx(body.data, NULL);
    buf_free(&body);
    o = d ? first_obj(d) : NULL;
    if (o) {
      i32 xy[2 * SHAPE_MAXPTS], plain[2 * SHAPE_MAXPTS];
      int closed, i, found = 0;
      u32 n = shape_points_im(o, o->shape, o->cx, o->cy, xy, SHAPE_MAXPTS, &closed), m = shape_points(o->shape, o->cx, o->cy, plain, SHAPE_MAXPTS, &closed);
      if (k == 0) ok("adjusted rounded rectangle: corners half the shorter side", o->shape == SH_ROUNDRECT && o->fx.adjset == 1 && o->fx.adj[0] == 50000 && n == m && xy[0] == o->cx - 500 && plain[0] == o->cx - 166);
      else if (k == 1) {
        /* the point at (w/2 + 0.7w, h/2 - 0.1h): to the right of the box */
        for (i = 0; i < (int)n; i++) if (xy[2 * i] == o->cx / 2 + o->cx * 7 / 10 && xy[2 * i + 1] == o->cy / 2 - o->cy / 10) found = 1;
        ok("adjusted callout: its point where adj1/adj2 put it", o->fx.adjset == 3 && found);
      } else {
        for (i = 0; i < (int)n; i++) if (xy[2 * i + 1] == o->cy / 2 - o->cy / 10) found = 1;
        ok("adjusted arrow: its shaft a fifth of the height", o->shape == SH_RARROW && found && xy[1] == o->cy / 2 - o->cy / 10);
      }
    } else ok("adjusted preset read", 0);
    xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
    ok("adjustments written back", xml && (k == 0 ? strstr(xml, "<a:gd name=\"adj\" fmla=\"val 50000\"/>") != NULL : k == 1 ? strstr(xml, "<a:gd name=\"adj1\" fmla=\"val 70000\"/><a:gd name=\"adj2\" fmla=\"val -10000\"/>") != NULL
                                       : strstr(xml, "<a:gd name=\"adj1\" fmla=\"val 20000\"/>") != NULL));
    free(xml);
    if (d) doc_free(d);
  }
}
/* (parity 2026-12-30) a line's ends: each a:headEnd/a:tailEnd kind and size read, drawn, written back */
static void line_ends(void)
{
  Buf body;
  Doc *d, *e = NULL;
  const Image *o;
  char *xml;
  buf_init(&body);
  buf_printf(&body, "<w:p><w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
             "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"1000000\" cy=\"0\"/><wp:wrapNone/><wp:docPr id=\"1\" name=\"Line 1\"/>"
             "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvCnPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1000000\" cy=\"0\"/></a:xfrm>"
             "<a:prstGeom prst=\"line\"><a:avLst/></a:prstGeom>"
             "<a:ln w=\"25400\" cap=\"rnd\"><a:solidFill><a:srgbClr val=\"0000FF\"/></a:solidFill><a:headEnd type=\"oval\" w=\"sm\" len=\"sm\"/><a:tailEnd type=\"stealth\" w=\"lg\" len=\"lg\"/></a:ln></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
             "</wp:anchor></w:drawing></w:r></w:p>", NS);
  d = wp9_mini_docx(body.data, NULL);
  buf_free(&body);
  o = d ? first_obj(d) : NULL;
  ok("line ends read", o && o->shape == SH_ARROW && o->fx.head == AE_OVAL && o->fx.headw == 0 && o->fx.headl == 0 && o->fx.tail == AE_STEALTH && o->fx.tailw == 2 && o->fx.taill == 2 && o->fx.cap == 1);
  if (o) {
    i32 xy[4 * AE_MAXPTS];
    int np[2], n = shape_ends(o, o->cx, o->cy, 40, xy, np), k, right = 1;
    for (k = 0; k < np[1] && n == 2; k++) if (xy[2 * AE_MAXPTS + 2 * k] > o->cx) right = 0;
    ok("line ends: an oval at the start, a stealth arrow at the end", n == 2 && np[0] == AE_MAXPTS && np[1] == 4 && xy[2 * AE_MAXPTS] == o->cx && right
       && xy[0] < 0 && xy[0] > -200 && xy[2 * AE_MAXPTS + 3] - xy[2 * AE_MAXPTS + 7] == 200);
  }
  {
    Image plain;
    i32 xy[4 * AE_MAXPTS];
    int np[2];
    memset(&plain, 0, sizeof plain);
    plain.kind = OBJ_SHAPE; plain.shape = SH_ARROW;
    ok("line ends: an arrow's own end, a triangle", shape_ends(&plain, 1440, 0, 20, xy, np) == 1 && np[0] == 3 && xy[0] == 1440);
    plain.shape = SH_LINE;
    ok("line ends: a plain line has none", shape_ends(&plain, 1440, 0, 20, xy, np) == 0);
  }
  xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
  ok("line ends written back", xml && strstr(xml, "cap=\"rnd\"") && strstr(xml, "<a:headEnd type=\"oval\" w=\"sm\" len=\"sm\"/><a:tailEnd type=\"stealth\" w=\"lg\" len=\"lg\"/>"));
  free(xml);
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (parity 2026-12-30) elbow and curved connectors come in as freeforms with their turn where adj1 says */
static void docx_connectors(void)
{
  static const char *const kinds[2] = { "bentConnector3", "curvedConnector3" };
  int k;
  for (k = 0; k < 2; k++) {
    Buf body;
    Doc *d;
    const Image *o;
    char *xml;
    buf_init(&body);
    buf_printf(&body, "<w:p><w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
               "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"1000000\" cy=\"500000\"/><wp:wrapNone/><wp:docPr id=\"1\" name=\"Connector 1\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvCnPr/><wps:spPr><a:xfrm flipV=\"1\"><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1000000\" cy=\"500000\"/></a:xfrm>"
               "<a:prstGeom prst=\"%s\"><a:avLst><a:gd name=\"adj1\" fmla=\"val 25000\"/></a:avLst></a:prstGeom>"
               "<a:ln w=\"12700\"><a:solidFill><a:srgbClr val=\"FF0000\"/></a:solidFill><a:tailEnd type=\"triangle\"/></a:ln></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
               "</wp:anchor></w:drawing></w:r></w:p>", NS, kinds[k]);
    d = wp9_mini_docx(body.data, NULL);
    buf_free(&body);
    o = d ? first_obj(d) : NULL;
    ok(k ? "curved connector read as a freeform" : "elbow connector read as a freeform", o && o->shape == SH_FREEFORM && o->ff && o->ff->np == 1 && !o->ff->p[0].closed
       && o->lcolor == 0xFF0000 && o->fill == COLOR_AUTO && (o->flip & 2));
    if (k == 0) ok("elbow connector: turns at a quarter of its width", o && o->ff && o->ff->p[0].n == 4 && o->ff->p[0].xy[2] == 250000 && o->ff->p[0].xy[5] == 500000 && o->ff->p[0].xy[6] == 1000000);
    else ok("curved connector: through the middle at a quarter of its width", o && o->ff && o->ff->p[0].n == 17 && o->ff->p[0].xy[16] == 250000 && o->ff->p[0].xy[17] == 250000
            && o->ff->p[0].xy[32] == 1000000 && o->ff->p[0].xy[33] == 500000);
    xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
    ok(k ? "curved connector written back" : "elbow connector written back", xml && strstr(xml, "<a:custGeom>") && strstr(xml, "FF0000") && strstr(xml, "<a:tailEnd type=\"triangle\"/>"));
    if (o) {
      /* (its arrowhead at its end, pointing along its last stretch) */
      i32 ah[4 * AE_MAXPTS];
      int np[2], ne = shape_ends(o, o->cx, o->cy, 20, ah, np);
      i32 u, v;
      ff_point(o->ff, o->cx, o->cy, 0, o->ff->p[0].n - 1, &u, &v);
      ok(k ? "curved connector's arrowhead" : "elbow connector's arrowhead", o->fx.tail == AE_TRIANGLE && ne == 1 && np[0] == 3 && ah[0] == u && ah[1] == v);
    }
    free(xml);
    if (d) doc_free(d);
  }
}
static void docx_canvas(void)
{
  Image c, sh;
  Doc *d, *b;
  const Image *o;
  char *xml;
  ok("canvas_make", canvas_make(&c, 5000, 3000) && c.kind == OBJ_GROUP && c.canvas == CANVAS_GROUP && c.nkids == 1 && c.kids[0].canvas == CANVAS_BG);
  img_defaults(&sh);
  sh.kind = OBJ_SHAPE; sh.shape = SH_ELLIPSE; sh.cx = 1000; sh.cy = 800; sh.fill = 0x00FF00; sh.lstyle = PB_SINGLE; sh.lwidth = 6; sh.lcolor = 0;
  ok("canvas_add", canvas_add(&c, &sh, 500, 400) && c.nkids == 2);
  c.kids[0].fill = 0xEEEEEE;
  c.wrap = WRAP_INLINE;
  d = doc_with(&c);
  img_release(&c);
  xml = wp9_saved_xml(d, "word/document.xml");
  ok("canvas saved as wpc:wpc", xml && strstr(xml, "wordprocessingCanvas\"><wpc:wpc") && strstr(xml, "<wpc:bg><a:solidFill><a:srgbClr val=\"EEEEEE\"/>") &&
                                strstr(xml, "<wpc:whole>") && strstr(xml, "prst=\"ellipse\"") && !strstr(xml, "wpg:wgp"));
  free(xml);
  b = docx_again(d, NULL);
  o = b ? first_obj(b) : NULL;
  ok("canvas read back", o && o->kind == OBJ_GROUP && o->canvas == CANVAS_GROUP && o->nkids == 2 && o->kids[0].canvas == CANVAS_BG && o->kids[0].fill == 0xEEEEEE &&
                         o->kids[0].cx == 5000 && o->kids[1].shape == SH_ELLIPSE && o->kids[1].x == 500 && o->kids[1].y == 400 && o->kids[1].cx == 1000);
  if (b) doc_free(b);
  doc_free(d);
  /* an empty canvas survives too */
  canvas_make(&c, 4000, 2000);
  d = doc_with(&c);
  img_release(&c);
  b = docx_again(d, NULL);
  o = b ? first_obj(b) : NULL;
  ok("empty canvas read back", o && o->canvas == CANVAS_GROUP && o->nkids == 1 && o->cx == 4000);
  if (b) doc_free(b);
  doc_free(d);
  /* Word's canvas: a group in it, a line */
  {
    Buf body;
    buf_init(&body);
    buf_printf(&body, "<w:p><w:r><w:drawing><wp:inline %s><wp:extent cx=\"5486400\" cy=\"3200400\"/><wp:docPr id=\"1\" name=\"Canvas 1\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingCanvas\"><wpc:wpc><wpc:bg><a:noFill/></wpc:bg><wpc:whole><a:ln><a:solidFill><a:srgbClr val=\"FF0000\"/></a:solidFill></a:ln></wpc:whole>"
               "<wps:wsp><wps:cNvPr id=\"2\" name=\"Rectangle 2\"/><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"635000\" y=\"635000\"/><a:ext cx=\"1270000\" cy=\"635000\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
               "<wpg:wgp><wpg:cNvPr id=\"3\" name=\"Group 3\"/><wpg:cNvGrpSpPr/><wpg:grpSpPr><a:xfrm><a:off x=\"2540000\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"1270000\"/><a:chOff x=\"0\" y=\"0\"/><a:chExt cx=\"1270000\" cy=\"1270000\"/></a:xfrm></wpg:grpSpPr>"
               "<wps:wsp><wps:cNvPr id=\"4\" name=\"Oval 4\"/><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"635000\" cy=\"635000\"/></a:xfrm><a:prstGeom prst=\"ellipse\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
               "<wps:wsp><wps:cNvPr id=\"5\" name=\"Oval 5\"/><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"635000\" y=\"635000\"/><a:ext cx=\"635000\" cy=\"635000\"/></a:xfrm><a:prstGeom prst=\"ellipse\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
               "</wpg:wgp></wpc:wpc></a:graphicData></a:graphic></wp:inline></w:drawing></w:r></w:p>", NS);
    d = wp9_mini_docx(body.data, NULL);
    buf_free(&body);
    o = d ? first_obj(d) : NULL;
    ok("Word's canvas read", o && o->canvas == CANVAS_GROUP && o->nkids == 3 && o->kids[0].canvas == CANVAS_BG && o->kids[0].lstyle == PB_SINGLE && o->kids[0].lcolor == 0xFF0000 &&
                             o->kids[1].x == 1000 && o->kids[1].cx == 2000 && o->kids[2].kind == OBJ_GROUP && o->kids[2].nkids == 2 && o->kids[2].x == 4000 && o->cx == 8640 && o->chw == 8640);
    xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
    ok("Word's canvas written back", xml && strstr(xml, "<wpc:wpc") && strstr(xml, "<wpg:wgp") && strstr(xml, "FF0000"));
    free(xml);
    if (d) doc_free(d);
  }
}
/* (arexx branch) the presets Word draws in pieces: each a freeform of its pieces, written back as the preset */
static void docx_pieces(void)
{
  static const char *const prs[6] = { "noSmoking", "mathEqual", "mathNotEqual", "cornerTabs", "plaqueTabs", "squareTabs" };
  static const u32 npaths[6] = { 3, 2, 3, 4, 4, 4 };
  Buf body;
  Doc *d, *e;
  char *xml;
  int k, good = 1, inbox = 1, back = 1;
  buf_init(&body);
  buf_adds(&body, "<w:p>");
  for (k = 0; k < 6; k++)
    buf_printf(&body, "<w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"5\" %s><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>%d</wp:posOffset></wp:positionH>"
               "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"1270000\" cy=\"914400\"/><wp:wrapNone/><wp:docPr id=\"%d\" name=\"Shape\"/>"
               "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingShape\"><wps:wsp><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"914400\"/></a:xfrm>"
               "<a:prstGeom prst=\"%s\"><a:avLst>%s</a:avLst></a:prstGeom><a:solidFill><a:srgbClr val=\"C00000\"/></a:solidFill></wps:spPr><wps:bodyPr/></wps:wsp></a:graphicData></a:graphic>"
               "</wp:anchor></w:drawing></w:r>", NS, k * 1400000, k + 1, prs[k], k == 0 ? "<a:gd name=\"adj\" fmla=\"val 25000\"/>" : k == 2 ? "<a:gd name=\"adj2\" fmla=\"val 6000000\"/>" : "");
  buf_adds(&body, "</w:p>");
  d = wp9_mini_docx(body.data, NULL);
  buf_free(&body);
  for (k = 0; k < 6; k++) {
    const Image *im = d && k < d->nimages ? &d->images[k] : NULL;
    u32 q, i;
    if (!im || im->shape != SH_FREEFORM || !im->ff || im->ff->np != npaths[k] || (int)im->ff->prst != k + 1 || im->fill != 0xC00000) { good = 0; continue; }
    for (q = 0; q < im->ff->np; q++) {
      if (!im->ff->p[q].closed || im->ff->p[q].n < 3) good = 0;
      for (i = 0; i < im->ff->p[q].n; i++)
        if (im->ff->p[q].xy[2 * i] < -1 || im->ff->p[q].xy[2 * i] > im->ff->w + 1 || im->ff->p[q].xy[2 * i + 1] < -1 || im->ff->p[q].xy[2 * i + 1] > im->ff->h + 1) inbox = 0;
    }
  }
  ok("pieces: six presets read as freeforms of their pieces", good);
  ok("pieces: inside their boxes", inbox);
  {
    /* the equal sign's bars: 73% of the width, about the middle */
    const Freeform *f = d && d->nimages > 1 ? d->images[1].ff : NULL;
    ok("pieces: the equal sign's bars", f && f->np == 2 && f->p[0].xy[0] > f->w / 8 && f->p[0].xy[0] < f->w / 6 && f->p[0].xy[3] < f->h / 2 && f->p[1].xy[1] > f->h / 2
       && f->p[1].xy[5] - f->p[1].xy[1] > f->h / 5 && f->p[1].xy[5] - f->p[1].xy[1] < f->h / 4);
  }
  xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
  ok("pieces: written back as the presets", xml && strstr(xml, "<a:prstGeom prst=\"noSmoking\"><a:avLst><a:gd name=\"adj\" fmla=\"val 25000\"/></a:avLst>")
     && strstr(xml, "<a:prstGeom prst=\"mathNotEqual\"><a:avLst><a:gd name=\"adj2\" fmla=\"val 6000000\"/></a:avLst>") && strstr(xml, "prst=\"plaqueTabs\"") && !strstr(xml, "custGeom"));
  free(xml);
  e = d ? docx_again(d, NULL) : NULL;
  for (k = 0; k < 6; k++) if (!e || k >= e->nimages || !e->images[k].ff || (int)e->images[k].ff->prst != k + 1 || e->images[k].ff->np != npaths[k]) back = 0;
  ok("pieces: read back", back && e->images[0].ff->padj[0] == 25000);
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* (arexx branch) a canvas's connector glued to two of its shapes: the ends kept, with the ids the shapes get when saved */
static void docx_glued(void)
{
  Buf body;
  Doc *d, *e;
  const Image *o;
  char *xml;
  buf_init(&body);
  buf_printf(&body, "<w:p><w:r><w:drawing><wp:inline %s><wp:extent cx=\"5486400\" cy=\"3200400\"/><wp:docPr id=\"1\" name=\"Canvas 1\"/>"
             "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingCanvas\"><wpc:wpc><wpc:bg><a:noFill/></wpc:bg><wpc:whole><a:ln><a:noFill/></a:ln></wpc:whole>"
             "<wps:wsp><wps:cNvPr id=\"20\" name=\"Rectangle 20\"/><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"635000\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
             "<wps:wsp><wps:cNvPr id=\"21\" name=\"Oval 21\"/><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"3175000\" y=\"1905000\"/><a:ext cx=\"1270000\" cy=\"635000\"/></a:xfrm><a:prstGeom prst=\"ellipse\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
             "<wps:wsp><wps:cNvPr id=\"22\" name=\"Elbow Connector 22\"/><wps:cNvCnPr><a:stCxn id=\"20\" idx=\"3\"/><a:endCxn id=\"21\" idx=\"1\"/></wps:cNvCnPr><wps:spPr><a:xfrm><a:off x=\"1270000\" y=\"317500\"/><a:ext cx=\"1905000\" cy=\"1905000\"/></a:xfrm>"
             "<a:prstGeom prst=\"bentConnector3\"><a:avLst/></a:prstGeom><a:ln><a:solidFill><a:srgbClr val=\"000000\"/></a:solidFill></a:ln></wps:spPr><wps:bodyPr/></wps:wsp>"
             "<wps:wsp><wps:cNvPr id=\"23\" name=\"Straight Connector 23\"/><wps:cNvCnPr><a:stCxn id=\"21\" idx=\"7\"/><a:endCxn id=\"99\" idx=\"0\"/></wps:cNvCnPr><wps:spPr><a:xfrm><a:off x=\"3810000\" y=\"0\"/><a:ext cx=\"0\" cy=\"1905000\"/></a:xfrm>"
             "<a:prstGeom prst=\"straightConnector1\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
             "</wpc:wpc></a:graphicData></a:graphic></wp:inline></w:drawing></w:r></w:p>", NS);
  d = wp9_mini_docx(body.data, NULL);
  buf_free(&body);
  o = d ? first_obj(d) : NULL;
  ok("glued connector read", o && o->nkids == 5 && o->kids[1].nvid == 20 && o->kids[3].cxn[0] == 20 && o->kids[3].cxi[0] == 3 && o->kids[3].cxn[1] == 21 && o->kids[3].cxi[1] == 1
     && o->kids[3].shape == SH_FREEFORM && o->kids[4].cxn[0] == 21 && o->kids[4].cxi[0] == 7);
  /* written: the canvas takes id 1, the shapes 2 and 3; an end glued to a shape that isn't there is dropped */
  xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
  {
    const char *p = xml ? strstr(xml, "<wpc:wpc") : NULL;
    unsigned long a = 0;
    char w1[120], w2[80];
    if (p && (p = strstr(p, "<wps:cNvPr id=\""))) a = strtoul(p + 15, NULL, 10);
    snprintf(w1, sizeof w1, "<wps:cNvCnPr><a:stCxn id=\"%lu\" idx=\"3\"/><a:endCxn id=\"%lu\" idx=\"1\"/></wps:cNvCnPr>", a, a + 1);
    snprintf(w2, sizeof w2, "<wps:cNvCnPr><a:stCxn id=\"%lu\" idx=\"7\"/></wps:cNvCnPr>", a + 1);
    ok("glued connector written with the shapes' new ids", a && strstr(xml, w1) && strstr(xml, w2) && !strstr(xml, "id=\"99\""));
  }
  free(xml);
  e = d ? docx_again(d, NULL) : NULL;
  o = e ? first_obj(e) : NULL;
  ok("glued connector read back", o && o->nkids == 5 && o->kids[3].cxn[0] == o->kids[1].nvid && o->kids[3].cxn[1] == o->kids[2].nvid && o->kids[3].cxi[0] == 3);
  if (e) doc_free(e);
  if (d) doc_free(d);
}
/* Word's own ink: a w14:contentPart naming an InkML part, with a picture standing in for it */
static void docx_native(void)
{
  static const char ink[] = "<inkml:ink xmlns:inkml=\"http://www.w3.org/2003/InkML\"><inkml:definitions><inkml:brush xml:id=\"br0\">"
    "<inkml:brushProperty name=\"width\" value=\"0.05\" units=\"cm\"/><inkml:brushProperty name=\"color\" value=\"#ED1C24\"/></inkml:brush></inkml:definitions>"
    "<inkml:trace contextRef=\"#ctx0\" brushRef=\"#br0\">100 100 0,'50'0'0,0 0 0,\"10\"0 0,!200 !200 0</inkml:trace><inkml:trace brushRef=\"#br0\">0 300, 300 300</inkml:trace></inkml:ink>";
  ZipWriter z;
  Buf doc, rels;
  Doc *d = NULL, *b;
  char err[100];
  unsigned lost = 0;
  const Image *o;
  char *xml;
  static const char ct[] = "<?xml version=\"1.0\"?><Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default Extension=\"xml\" ContentType=\"application/xml\"/>"
    "<Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/>"
    "<Override PartName=\"/word/ink/ink1.xml\" ContentType=\"application/inkml+xml\"/></Types>";
  static const char pkg[] = "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
    "<Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/></Relationships>";
  buf_init(&doc); buf_init(&rels);
  buf_printf(&doc, "<?xml version=\"1.0\"?><w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\" xmlns:w14=\"http://schemas.microsoft.com/office/word/2010/wordml\" %s><w:body>"
             "<w:p><w:r><w:t>Before</w:t></w:r><w:r><mc:AlternateContent><mc:Choice Requires=\"wpi\"><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"3\"><wp:simplePos x=\"0\" y=\"0\"/>"
             "<wp:positionH relativeFrom=\"column\"><wp:posOffset>635000</wp:posOffset></wp:positionH><wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV>"
             "<wp:extent cx=\"1270000\" cy=\"1270000\"/><wp:wrapNone/><wp:docPr id=\"7\" name=\"Ink 7\"/><a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingInk\">"
             "<w14:contentPart bwMode=\"auto\" r:id=\"rId9\"><w14:nvContentPartPr><w14:cNvContentPartPr/></w14:nvContentPartPr><w14:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"1270000\"/></w14:xfrm></w14:contentPart>"
             "</a:graphicData></a:graphic></wp:anchor></w:drawing></mc:Choice><mc:Fallback><w:pict/></mc:Fallback></mc:AlternateContent></w:r>"
             "<w:r><w:drawing><wp:anchor behindDoc=\"0\" relativeHeight=\"4\"><wp:simplePos x=\"0\" y=\"0\"/><wp:positionH relativeFrom=\"column\"><wp:posOffset>0</wp:posOffset></wp:positionH>"
             "<wp:positionV relativeFrom=\"paragraph\"><wp:posOffset>0</wp:posOffset></wp:positionV><wp:extent cx=\"2540000\" cy=\"1270000\"/><wp:wrapNone/><wp:docPr id=\"8\" name=\"Group 8\"/>"
             "<a:graphic><a:graphicData uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingGroup\"><wpg:wgp><wpg:cNvGrpSpPr/><wpg:grpSpPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"2540000\" cy=\"1270000\"/>"
             "<a:chOff x=\"0\" y=\"0\"/><a:chExt cx=\"2540000\" cy=\"1270000\"/></a:xfrm></wpg:grpSpPr>"
             "<wps:wsp><wps:cNvPr id=\"9\" name=\"Box\"/><wps:cNvSpPr/><wps:spPr><a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"1270000\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></wps:spPr><wps:bodyPr/></wps:wsp>"
             "<mc:AlternateContent><mc:Choice Requires=\"wpi\"><w14:contentPart bwMode=\"auto\" r:id=\"rId9\"><w14:nvContentPartPr><w14:cNvPr id=\"10\" name=\"Ink 10\"/><w14:cNvContentPartPr/></w14:nvContentPartPr>"
             "<w14:xfrm><a:off x=\"1270000\" y=\"0\"/><a:ext cx=\"1270000\" cy=\"635000\"/></w14:xfrm></w14:contentPart></mc:Choice><mc:Fallback><pic:pic xmlns:pic=\"http://schemas.openxmlformats.org/drawingml/2006/picture\">"
             "<pic:nvPicPr><pic:cNvPr id=\"10\" name=\"Ink 10\"/><pic:cNvPicPr/></pic:nvPicPr><pic:blipFill><a:blip r:embed=\"rIdNone\"/></pic:blipFill><pic:spPr/></pic:pic></mc:Fallback></mc:AlternateContent>"
             "</wpg:wgp></a:graphicData></a:graphic></wp:anchor></w:drawing></w:r></w:p></w:body></w:document>", NS);
  buf_adds(&rels, "<?xml version=\"1.0\"?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
                  "<Relationship Id=\"rId9\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/customXml\" Target=\"ink/ink1.xml\"/></Relationships>");
  zip_begin(&z);
  zip_add(&z, "[Content_Types].xml", ct, strlen(ct));
  zip_add(&z, "_rels/.rels", pkg, strlen(pkg));
  zip_add(&z, "word/document.xml", doc.data, doc.len);
  zip_add(&z, "word/_rels/document.xml.rels", rels.data, rels.len);
  zip_add(&z, "word/ink/ink1.xml", ink, strlen(ink));
  if (zip_finish(&z)) d = docx_load((const u8 *)z.out.data, z.out.len, &lost, err, sizeof err);
  zip_free(&z); buf_free(&doc); buf_free(&rels);
  o = d ? first_obj(d) : NULL;
  ok("Word's ink read", o && o->shape == SH_FREEFORM && o->ff && o->ff->raw && strstr(o->ff->raw, "contentPart") && o->ff->rawpart && !strcmp(o->ff->rawpart, "word/ink/ink1.xml") && !lost);
  ok("Word's ink: its traces", o && o->ff && o->ff->np == 2 && o->ff->p[0].n == 5 && o->lcolor == 0xED1C24 && o->lwidth >= 10 && o->lwidth <= 12);
  if (o && o->ff && o->ff->np) {
    /* 100,100 then +50 (so 150), 150 again, then second differences: velocity 0 + 10 = 10 -> 160 */
    const i32 *q = o->ff->p[0].xy;
    ok("Word's ink: differences decoded", q[0] < q[2] && q[2] == q[4] && q[6] > q[4] && q[1] == q[3]);
  }
  ok("Word's ink part kept", d && keep_find(d, "word/ink/ink1.xml") >= 0);
  {
    /* the group: a box, and the ink (its picture stand-in not read) */
    u32 i;
    const Image *g = NULL;
    for (i = 0; d && i < (u32)d->nimages; i++) if (d->images[i].kind == OBJ_GROUP) g = &d->images[i];
    ok("Word's ink in a group", g && g->nkids == 2 && g->kids[1].ff && g->kids[1].ff->raw && g->kids[1].x == 2000 && g->kids[1].cx == 2000);
  }
  xml = d ? wp9_saved_xml(d, "word/document.xml") : NULL;
  ok("Word's ink written back", xml && strstr(xml, "uri=\"http://schemas.microsoft.com/office/word/2010/wordprocessingInk\"><w14:contentPart") &&
                                strstr(xml, "Requires=\"wpi\"><w14:contentPart"));
  free(xml);
  b = d ? docx_again(d, &lost) : NULL;
  o = b ? first_obj(b) : NULL;
  ok("Word's ink twice", o && o->ff && o->ff->raw && o->ff->np == 2 && b && keep_find(b, "word/ink/ink1.xml") >= 0);
  if (b) doc_free(b);
  if (d) doc_free(d);
}

void test_wp20(void)
{
  recogniser();
  strokes();
  docx_ink();
  docx_canvas();
  docx_connectors();
  line_ends();
  preset_adjust();
  preset_inner();
  preset_more();
  insert_connectors();
  docx_native();
  docx_glued();
  docx_pieces();
}
