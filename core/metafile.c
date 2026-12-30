/* metafile.c - see metafile.h (parity 2026-12-30). The records become a content stream in Quill's
   subset of PDF's operators (core/raster.c), in hundredths of a point with y up; raster.c draws it
   and pdf.c's png_encode keeps the pixels. Every read is checked against the record and the file:
   metafiles come from documents, so they are treated as hostile. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "metafile.h"
#include "chart.h"           /* chart_nofp */
#include "raster.h"
#include "image.h"
#include "pdf.h"

FontSet *mf_fonts;

#define MAXOBJ 1024                    /* objects a file may hold at once */
#define MAXIMG 64                      /* bitmaps drawn */
#define MAXFONT 16                     /* faces used for text */
#define MAXOUT (6u << 20)              /* the content stream's limit */
#define PI2 6.283185307179586

static u32 g16(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8; }
static i32 s16(const u8 *p) { return (i32)(short)(p[0] | p[1] << 8); }
static u32 g32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
static i32 s32(const u8 *p) { return (i32)g32(p); }
static double f32(const u8 *p)
{
  /* an IEEE single, read by its bits (so no float type is needed) */
  u32 v = g32(p), m = v & 0x7FFFFF;
  int e = (int)(v >> 23 & 255);
  double r;
  if (e == 255) return 0;
  if (!e) r = (double)(long)m / 8388608.0 * 1.1754943508222875e-38;
  else {
    r = 1.0 + (double)(long)m / 8388608.0;
    for (e -= 127; e > 0; e--) r *= 2;
    for (; e < 0; e++) r /= 2;
  }
  if (r > 1e9) r = 1e9;
  return v >> 31 ? -r : r;
}

enum { OB_NONE, OB_PEN, OB_BRUSH, OB_FONT, OB_OTHER };
typedef struct {
  u8 kind;
  u8 style;                            /* pen: PS_ (0-6, low bits); brush: BS_ */
  u32 color;                           /* COLORREF: 0x00BBGGRR */
  i32 width;                           /* pen width, logical; 0 a pixel */
  i32 height, escape, weight;          /* font: LOGFONT's lfHeight, lfEscapement (tenths of a degree), weight */
  u8 italic, underline, strike, symbol;
  char face[40];
} Obj;
typedef struct {
  int mapmode;
  double wox, woy, wex, wey, vox, voy, vex, vey;
  double xf[6];                        /* world transform: m11 m12 m21 m22 dx dy */
  Obj pen, brush, font;
  u32 textcolor, bkcolor;
  int bkmode, polyfill, talign;
  double cx, cy;                       /* the current position, logical */
} DC;

typedef struct {
  int wmf;
  double F0x, F0y, Fw, Fh;             /* EMF: the frame in device pixels; WMF: unused */
  double Wout, Hout;                   /* the picture, hundredths of a point */
  double devmm[2];                     /* EMF: device pixels per millimetre */
  DC dc, stack[16]; int sp, qdepth[16];
  Obj obj[MAXOBJ]; u32 nobj;
  Buf out;                             /* the content */
  Buf path; int inpath;                /* a path being collected (BeginPath .. EndPath) */
  int drawn;                           /* anything painted */
  FontSet *fs;
  Face *faces[MAXFONT]; int nfaces;
  Image imgs[MAXIMG]; int nimgs;
  const u8 *d; u32 n;
} M;

/* ---- coordinates: logical to hundredths of a point (y up) */
static void map_xy(M *m, double lx, double ly, double *ox, double *oy)
{
  DC *c = &m->dc;
  double px, py, dx, dy;
  if (m->wmf) {
    double we = c->wex ? c->wex : 1, he = c->wey ? c->wey : 1;
    *ox = (lx - c->wox) * m->Wout / we;
    *oy = m->Hout - (ly - c->woy) * m->Hout / he;
    return;
  }
  px = c->xf[0] * lx + c->xf[2] * ly + c->xf[4];
  py = c->xf[1] * lx + c->xf[3] * ly + c->xf[5];
  if (c->mapmode == 1) { dx = px - c->wox + c->vox; dy = py - c->woy + c->voy; }
  else {
    dx = (px - c->wox) * (c->wex ? c->vex / c->wex : 1) + c->vox;
    dy = (py - c->woy) * (c->wey ? c->vey / c->wey : 1) + c->voy;
  }
  *ox = (dx - m->F0x) * m->Wout / (m->Fw ? m->Fw : 1);
  *oy = m->Hout - (dy - m->F0y) * m->Hout / (m->Fh ? m->Fh : 1);
}
/* numbers written are kept within some times the picture's size (raster.c's fixed point would
   overflow far outside it; nothing out there shows) */
static double lim = 1e6;
static long clampl(double v) { return v > lim ? (long)lim : v < -lim ? -(long)lim : (long)(v < 0 ? v - 0.5 : v + 0.5); }
/* the length a logical distance d becomes (the larger of across and down) */
static double map_len(M *m, double d)
{
  double x0, y0, x1, y1, x2, y2, a, b;
  map_xy(m, 0, 0, &x0, &y0); map_xy(m, d, 0, &x1, &y1); map_xy(m, 0, d, &x2, &y2);
  a = (x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0);
  b = (x2 - x0) * (x2 - x0) + (y2 - y0) * (y2 - y0);
  a = a > b ? a : b;
  /* a square root by Newton's method (no maths library) */
  if (a <= 0) return 0;
  {
    double r = a > 1 ? a / 2 : 1;
    int i;
    for (i = 0; i < 40; i++) r = (r + a / r) / 2;
    return r;
  }
}
/* one device pixel (a cosmetic pen), hundredths of a point */
static double pixel(M *m) { return m->wmf ? 75 : m->Wout / (m->Fw ? m->Fw : 1); }

/* ---- the content */
static Buf *dst(M *m) { return m->inpath ? &m->path : &m->out; }
static void pt(M *m, double lx, double ly, const char *op)
{
  double ox, oy;
  map_xy(m, lx, ly, &ox, &oy);
  buf_printf(dst(m), "%ld %ld %s\n", clampl(ox), clampl(oy), op);
}
static void opt(M *m, double ox, double oy, const char *op) { buf_printf(dst(m), "%ld %ld %s\n", clampl(ox), clampl(oy), op); }
static void colour(Buf *b, u32 c, const char *op)
{
  buf_printf(b, "%u.%03u %u.%03u %u.%03u %s\n", (c & 255) / 255, (c & 255) % 255 * 1000 / 255, (c >> 8 & 255) / 255, (c >> 8 & 255) % 255 * 1000 / 255,
             (c >> 16 & 255) / 255, (c >> 16 & 255) % 255 * 1000 / 255, op);
}
static int pen_on(M *m) { return m->dc.pen.kind == OB_PEN && (m->dc.pen.style & 15) != 5; }
static int brush_on(M *m) { return m->dc.brush.kind == OB_BRUSH && m->dc.brush.style != 1; }
static void set_pen(M *m)
{
  double w = m->dc.pen.width > 0 ? map_len(m, m->dc.pen.width) : pixel(m);
  int st = m->dc.pen.style & 15;
  if (w < 1) w = 1;
  colour(&m->out, m->dc.pen.color, "RG");
  buf_printf(&m->out, "%ld w\n", clampl(w));
  if (st >= 1 && st <= 4) {
    long a = clampl(w * 3), b = clampl(w);
    if (st == 1) buf_printf(&m->out, "[%ld %ld] 0 d\n", a, b);
    else if (st == 2) buf_printf(&m->out, "[%ld %ld] 0 d\n", b, b);
    else if (st == 3) buf_printf(&m->out, "[%ld %ld %ld %ld] 0 d\n", a, b, b, b);
    else buf_printf(&m->out, "[%ld %ld %ld %ld %ld %ld] 0 d\n", a, b, b, b, b, b);
  } else buf_adds(&m->out, "[] 0 d\n");
}
static void set_brush(M *m)
{
  u32 c = m->dc.brush.color;
  if (m->dc.brush.style == 3 || m->dc.brush.style == 5 || m->dc.brush.style == 6) c = 0xC0C0C0;   /* (a pattern: grey) */
  colour(&m->out, c, "rg");
}
/* the path just written painted: closed shapes filled and outlined, open ones outlined */
static void paint(M *m, int closed)
{
  int f = closed && brush_on(m), s = pen_on(m);
  if (m->inpath) return;
  if (!f && !s) { buf_adds(&m->out, "n\n"); return; }
  if (f) set_brush(m);
  if (s) set_pen(m);
  buf_adds(&m->out, f && s ? (m->dc.polyfill == 1 ? "B*\n" : "B\n") : f ? (m->dc.polyfill == 1 ? "f*\n" : "f\n") : "S\n");
  m->drawn = 1;
}

/* ---- shapes, given logical points */
static void poly(M *m, const double *x, const double *y, u32 n, int close)
{
  u32 i;
  if (!n) return;
  for (i = 0; i < n; i++) pt(m, x[i], y[i], i ? "l" : "m");
  if (close) buf_adds(dst(m), "h\n");
}
/* a cubic Bezier from the current output point (x0, y0) through three logical points, as lines */
static void bezier(M *m, double *x0, double *y0, const double *bx, const double *by)
{
  double ox[3], oy[3];
  int i, k;
  for (k = 0; k < 3; k++) map_xy(m, bx[k], by[k], &ox[k], &oy[k]);
  for (i = 1; i <= 16; i++) {
    double t = i / 16.0, u = 1 - t;
    double a = u * u * u, b = 3 * u * u * t, c = 3 * u * t * t, e = t * t * t;
    opt(m, a * *x0 + b * ox[0] + c * ox[1] + e * ox[2], a * *y0 + b * oy[0] + c * oy[1] + e * oy[2], "l");
  }
  *x0 = ox[2]; *y0 = oy[2];
}
/* sin and cos of a turn's fraction t (Taylor series after reducing to the first octant) */
static double sin_t(double t)
{
  double x, x2, s;
  int neg = 0;
  t -= (double)(long)t;
  if (t < 0) t += 1;
  if (t > 0.5) { t -= 0.5; neg = 1; }
  if (t > 0.25) t = 0.5 - t;
  x = t * PI2; x2 = x * x;
  s = x * (1 - x2 / 6 * (1 - x2 / 20 * (1 - x2 / 42 * (1 - x2 / 72))));
  return neg ? -s : s;
}
static double cos_t(double t) { return sin_t(t + 0.25); }
/* the turn fraction (0-1) of the direction (x, y), y up: the nearest of 256 directions, then
   halved in on by the side the direction lies (no maths library) */
static double atan_t(double x, double y)
{
  double lo, hi, best = 0, bd = -1e300;
  int i;
  if (!x && !y) return 0;
  for (i = 0; i < 256; i++) {
    double t = i / 256.0, dot = cos_t(t) * x + sin_t(t) * y;
    if (dot > bd) { bd = dot; best = t; }
  }
  lo = best - 1 / 256.0; hi = best + 1 / 256.0;
  for (i = 0; i < 24; i++) {
    double mid = (lo + hi) / 2;
    if (cos_t(mid) * y - sin_t(mid) * x > 0) lo = mid; else hi = mid;
  }
  best = (lo + hi) / 2;
  return best < 0 ? best + 1 : best >= 1 ? best - 1 : best;
}
/* the ellipse in the box, or its arc from the direction of (sx, sy) to that of (ex, ey)
   counter-clockwise as seen (kind 0 whole, 1 arc, 2 chord, 3 pie) */
static void ellipse(M *m, double l, double t, double r, double b, int kind, double sx, double sy, double ex, double ey)
{
  double cx = (l + r) / 2, cy = (t + b) / 2, rx = (r - l) / 2, ry = (b - t) / 2, a0 = 0, a1 = 1;
  int i, n;
  if (rx < 0) rx = -rx;
  if (ry < 0) ry = -ry;
  if (kind) {
    a0 = atan_t((sx - cx) / (rx ? rx : 1), -(sy - cy) / (ry ? ry : 1));
    a1 = atan_t((ex - cx) / (rx ? rx : 1), -(ey - cy) / (ry ? ry : 1));
    if (a1 <= a0) a1 += 1;
  }
  n = (int)((a1 - a0) * 64) + 2;
  for (i = 0; i <= n; i++) {
    double a = a0 + (a1 - a0) * i / n;
    pt(m, cx + rx * cos_t(a), cy - ry * sin_t(a), i ? "l" : "m");
  }
  if (kind == 3) pt(m, cx, cy, "l");
  if (kind != 1) buf_adds(dst(m), "h\n");
}
static void rect(M *m, double l, double t, double r, double b)
{
  pt(m, l, t, "m"); pt(m, r, t, "l"); pt(m, r, b, "l"); pt(m, l, b, "l");
  buf_adds(dst(m), "h\n");
}
static void roundrect(M *m, double l, double t, double r, double b, double cw, double ch)
{
  double rx = cw / 2, ry = ch / 2, cx[4], cy[4];
  int k, i;
  if (rx < 0) rx = -rx;
  if (ry < 0) ry = -ry;
  if (rx > (r - l) / 2) rx = (r - l) / 2;
  if (ry > (b - t) / 2) ry = (b - t) / 2;
  cx[0] = r - rx; cy[0] = t + ry; cx[1] = l + rx; cy[1] = t + ry; cx[2] = l + rx; cy[2] = b - ry; cx[3] = r - rx; cy[3] = b - ry;
  for (k = 0; k < 4; k++)
    for (i = 0; i <= 8; i++) {
      double a = (k + i / 8.0) / 4;
      pt(m, cx[k] + rx * cos_t(a), cy[k] - ry * sin_t(a), k || i ? "l" : "m");
    }
  buf_adds(dst(m), "h\n");
}
static void fill_rect_colour(M *m, double l, double t, double r, double b, u32 c)
{
  int was = m->inpath;
  m->inpath = 0;
  rect(m, l, t, r, b);
  colour(&m->out, c, "rg");
  buf_adds(&m->out, "f\n");
  m->inpath = was;
  m->drawn = 1;
}

/* ---- text */
static Face *face_for(M *m, const Obj *f, int *fi)
{
  Face *fc;
  int i;
  const char *fam = f->face[0] ? f->face : "Arial";
  if (!m->fs) return NULL;
  if (f->symbol || !strcmp(fam, "Symbol") || !strncmp(fam, "MT Extra", 8)) fam = "Liberation Serif";
  if (!(fc = fonts_face(m->fs, fam, f->weight >= 600, f->italic))) return NULL;
  for (i = 0; i < m->nfaces; i++) if (m->faces[i] == fc) { *fi = i; return fc; }
  if (m->nfaces == MAXFONT) { *fi = 0; return m->faces[0]; }
  m->faces[m->nfaces] = fc; *fi = m->nfaces++;
  return fc;
}
/* the Symbol font's letters as Unicode (its 0x20-0xFE, in the Private Use Area as F020-F0FE too) */
static u32 symbol_cp(u32 c)
{
  static const u16 tab[96] = {
    0x0020, 0x0021, 0x2200, 0x0023, 0x2203, 0x0025, 0x0026, 0x220B, 0x0028, 0x0029, 0x2217, 0x002B, 0x002C, 0x2212, 0x002E, 0x002F,
    0x0030, 0x0031, 0x0032, 0x0033, 0x0034, 0x0035, 0x0036, 0x0037, 0x0038, 0x0039, 0x003A, 0x003B, 0x003C, 0x003D, 0x003E, 0x003F,
    0x2245, 0x0391, 0x0392, 0x03A7, 0x0394, 0x0395, 0x03A6, 0x0393, 0x0397, 0x0399, 0x03D1, 0x039A, 0x039B, 0x039C, 0x039D, 0x039F,
    0x03A0, 0x0398, 0x03A1, 0x03A3, 0x03A4, 0x03A5, 0x03C2, 0x03A9, 0x039E, 0x03A8, 0x0396, 0x005B, 0x2234, 0x005D, 0x22A5, 0x005F,
    0x203E, 0x03B1, 0x03B2, 0x03C7, 0x03B4, 0x03B5, 0x03C6, 0x03B3, 0x03B7, 0x03B9, 0x03D5, 0x03BA, 0x03BB, 0x03BC, 0x03BD, 0x03BF,
    0x03C0, 0x03B8, 0x03C1, 0x03C3, 0x03C4, 0x03C5, 0x03D6, 0x03C9, 0x03BE, 0x03C8, 0x03B6, 0x007B, 0x007C, 0x007D, 0x223C, 0x0020 };
  static const u16 hi[32] = {   /* 0xC0-0xDF, the common ones */
    0x2135, 0x2111, 0x211C, 0x2118, 0x2297, 0x2295, 0x2205, 0x2229, 0x222A, 0x2283, 0x2287, 0x2284, 0x2282, 0x2286, 0x2208, 0x2209,
    0x2220, 0x2207, 0x00AE, 0x00A9, 0x2122, 0x220F, 0x221A, 0x22C5, 0x00AC, 0x2227, 0x2228, 0x21D4, 0x21D0, 0x21D1, 0x21D2, 0x21D3 };
  if (c >= 0xF020 && c <= 0xF0FF) c -= 0xF000;
  if (c >= 0x20 && c < 0x80) return tab[c - 0x20];
  if (c >= 0xC0 && c < 0xE0) return hi[c - 0xC0];
  if (c == 0xB1) return 0x00B1;
  if (c == 0xB4) return 0x00D7;
  if (c == 0xB8) return 0x00F7;
  if (c == 0xA3) return 0x2264;
  if (c == 0xB3) return 0x2265;
  if (c == 0xB9) return 0x2260;
  if (c == 0xBA) return 0x2261;
  if (c == 0xBB) return 0x2248;
  if (c == 0xAE) return 0x2192;
  if (c == 0xAC) return 0x2190;
  if (c == 0xA5) return 0x221E;
  if (c == 0xB6) return 0x2202;
  if (c == 0xF2) return 0x222B;
  if (c == 0xE5) return 0x2211;
  return c;
}
/* Windows-1252's 0x80-0x9F */
static u32 cp1252(u32 c)
{
  static const u16 t[32] = { 0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F,
                             0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178 };
  return c >= 0x80 && c < 0xA0 ? t[c - 0x80] : c;
}
/* text at logical (x, y): cps code points, dx their advances (logical; NULL: the font's) */
static void text(M *m, double x, double y, const u32 *cps, u32 n, const i32 *dx, int dxstep, u32 opts, const i32 *opaque)
{
  const Obj *f = &m->dc.font;
  Face *fc;
  int fi = 0, ta = m->dc.talign;
  double em, asc, desc, cs, sn, bx, by, ux, uy, w = 0, ox, oy, o2x, o2y, o3x, o3y, sx;
  u32 i;
  if (opaque && (opts & 2)) fill_rect_colour(m, opaque[0], opaque[1], opaque[2], opaque[3], m->dc.bkcolor);
  if (!n || f->kind != OB_FONT || !(fc = face_for(m, f, &fi))) return;
  em = f->height < 0 ? -f->height : f->height;
  if (!em) em = 12;
  if (f->height > 0 && fc->ascent + fc->descent > 0) em = em * (long)fc->upm / (fc->ascent + fc->descent);
  asc = em * fc->ascent / (fc->upm ? fc->upm : 1000); desc = em * fc->descent / (fc->upm ? fc->upm : 1000);
  cs = cos_t(f->escape / 3600.0); sn = sin_t(f->escape / 3600.0);
  bx = cs; by = -sn;                   /* the baseline's direction, logical (y down) */
  ux = -sn; uy = -cs;                  /* up */
  for (i = 0; i < n; i++) {
    if (dx) w += dx[i * dxstep];
    else { u16 g = ttf_glyph(fc, cps[i]); w += (double)(g < fc->nmetrics ? fc->adv[g] : fc->nmetrics ? fc->adv[fc->nmetrics - 1] : 0) * em / (fc->upm ? fc->upm : 1000); }
  }
  if (ta & 1) { x = m->dc.cx; y = m->dc.cy; }
  /* the reference point to the baseline's start */
  if ((ta & 24) == 0) { x -= ux * asc; y -= uy * asc; }
  else if ((ta & 24) == 8) { x += ux * desc; y += uy * desc; }
  if ((ta & 6) == 6) { x -= bx * w / 2; y -= by * w / 2; }
  else if ((ta & 6) == 2) { x -= bx * w; y -= by * w; }
  if (ta & 1) { m->dc.cx = x + bx * w; m->dc.cy = y + by * w; }
  map_xy(m, x, y, &ox, &oy);
  map_xy(m, x + bx * em, y + by * em, &o2x, &o2y);
  map_xy(m, x + ux * em, y + uy * em, &o3x, &o3y);
  colour(&m->out, m->dc.textcolor, "rg");
  buf_printf(&m->out, "BT /F%d 1 Tf\n", fi);
  sx = 0;
  for (i = 0; i < n; i++) {
    double px = x + bx * sx, py = y + by * sx, qx, qy;
    u32 c = f->symbol ? symbol_cp(cps[i]) : cp1252(cps[i]);
    u16 g = ttf_glyph(fc, c);
    map_xy(m, px, py, &qx, &qy);
    if (c > 32)
      buf_printf(&m->out, "%ld %ld %ld %ld %ld %ld Tm <%04X> Tj\n", clampl(o2x - ox), clampl(o2y - oy), clampl(o3x - ox), clampl(o3y - oy), clampl(qx), clampl(qy), (unsigned)g);
    if (dx) sx += dx[i * dxstep];
    else sx += (double)(g < fc->nmetrics ? fc->adv[g] : fc->nmetrics ? fc->adv[fc->nmetrics - 1] : 0) * em / (fc->upm ? fc->upm : 1000);
  }
  buf_adds(&m->out, "ET\n");
  if (f->underline || f->strike) {
    /* a bar a fourteenth of the size thick, under the baseline or through the middle */
    double off = f->underline ? -desc / 2 : asc / 3, th = em / 14, ax = x + ux * off, ay = y + uy * off;
    double p[4][2];
    int k, was = m->inpath;
    p[0][0] = ax; p[0][1] = ay; p[1][0] = ax + bx * w; p[1][1] = ay + by * w;
    p[2][0] = p[1][0] - ux * th; p[2][1] = p[1][1] - uy * th; p[3][0] = ax - ux * th; p[3][1] = ay - uy * th;
    m->inpath = 0;
    for (k = 0; k < 4; k++) pt(m, p[k][0], p[k][1], k ? "l" : "m");
    buf_adds(&m->out, "h f\n");
    m->inpath = was;
  }
  m->drawn = 1;
}

/* ---- bitmaps: a DIB (header, colours, bits) made a BMP file, drawn into the logical box */
static void dib(M *m, const u8 *bmi, u32 nbmi, const u8 *bits, u32 nbits, double x, double y, double w, double h,
                double sx, double sy, double sw, double sh)
{
  Image *im;
  u8 *f;
  u32 iw, ih, sz;
  double blx, bly, brx, bry, tlx, tly, fw, fh;
  if (m->nimgs == MAXIMG || nbmi < 12 || nbmi > 1100 || !nbits || nbits > (24u << 20)) return;
  if (g32(bmi) >= 40 && (g32(bmi + 16) == 4 || g32(bmi + 16) == 5)) {
    /* BI_JPEG, BI_PNG: the bits are the file */
    if (!(f = (u8 *)malloc(nbits))) return;
    memcpy(f, bits, nbits); sz = nbits;
  } else {
    sz = 14 + nbmi + nbits;
    if (!(f = (u8 *)malloc(sz))) return;
    f[0] = 'B'; f[1] = 'M';
    f[2] = (u8)sz; f[3] = (u8)(sz >> 8); f[4] = (u8)(sz >> 16); f[5] = (u8)(sz >> 24);
    memset(f + 6, 0, 4);
    f[10] = (u8)(14 + nbmi); f[11] = (u8)((14 + nbmi) >> 8); f[12] = f[13] = 0;
    memcpy(f + 14, bmi, nbmi); memcpy(f + 14 + nbmi, bits, nbits);
  }
  im = &m->imgs[m->nimgs];
  memset(im, 0, sizeof *im);
  if (!(im->type = (u8)img_info(f, sz, &iw, &ih)) || !iw || !ih) { free(f); return; }
  im->data = f; im->len = sz; im->pw = iw; im->ph = ih;
  /* the whole picture placed so that the part asked for lands on the box (clipped to it) */
  if (sw <= 0 || sh <= 0) { sx = sy = 0; sw = (long)iw; sh = (long)ih; }
  fw = w * (long)iw / sw; fh = h * (long)ih / sh;
  x -= sx * w / sw; y -= sy * h / sh;
  if (sw != (long)iw || sh != (long)ih || sx || sy) {
    double ax, ay, bx2, by2;
    map_xy(m, x + sx * w / sw, y + sy * h / sh, &ax, &ay); map_xy(m, x + sx * w / sw + w, y + sy * h / sh + h, &bx2, &by2);
    buf_printf(&m->out, "q %ld %ld %ld %ld re W n\n", clampl(ax < bx2 ? ax : bx2), clampl(ay < by2 ? ay : by2), clampl(ax < bx2 ? bx2 - ax : ax - bx2), clampl(ay < by2 ? by2 - ay : ay - by2));
  } else buf_adds(&m->out, "q\n");
  map_xy(m, x, y + fh, &blx, &bly); map_xy(m, x + fw, y + fh, &brx, &bry); map_xy(m, x, y, &tlx, &tly);
  {
    /* a bitmap far bigger than the picture, or far outside it, or of no size: not drawn */
    double big = (m->Wout > m->Hout ? m->Wout : m->Hout) * 4, ax = brx - blx, ay = bry - bly, cx2 = tlx - blx, cy2 = tly - bly;
    if (ax > big || ax < -big || ay > big || ay < -big || cx2 > big || cx2 < -big || cy2 > big || cy2 < -big ||
        blx > big || blx < -big || bly > big || bly < -big || (ax * cy2 - ay * cx2 < 1 && ax * cy2 - ay * cx2 > -1)) {
      buf_adds(&m->out, "Q\n"); free(im->data); im->data = NULL; return;
    }
  }
  buf_printf(&m->out, "%ld %ld %ld %ld %ld %ld cm /Im%d Do Q\n", clampl(brx - blx), clampl(bry - bly), clampl(tlx - blx), clampl(tly - bly), clampl(blx), clampl(bly), m->nimgs);
  m->nimgs++;
  m->drawn = 1;
}

static void dc_default(M *m)
{
  DC *c = &m->dc;
  memset(c, 0, sizeof *c);
  c->mapmode = 1;
  c->wex = c->wey = c->vex = c->vey = 1;
  c->xf[0] = c->xf[3] = 1;
  c->pen.kind = OB_PEN; c->pen.color = 0;
  c->brush.kind = OB_BRUSH; c->brush.color = 0xFFFFFF;
  c->font.kind = OB_FONT; c->font.height = -12; strcpy(c->font.face, "Arial");
  c->textcolor = 0; c->bkcolor = 0xFFFFFF; c->bkmode = 2; c->polyfill = 1;
}
static void stock(M *m, u32 k)
{
  DC *c = &m->dc;
  k &= 0x7FFFFFFF;
  if (k <= 5 || k == 18) { c->brush.kind = OB_BRUSH; c->brush.style = k == 5 ? 1 : 0; c->brush.color = k == 0 ? 0xFFFFFF : k == 1 ? 0xC0C0C0 : k == 2 ? 0x808080 : k == 3 ? 0x404040 : 0; }
  else if ((k >= 6 && k <= 8) || k == 19) { c->pen.kind = OB_PEN; c->pen.style = k == 8 ? 5 : 0; c->pen.width = 0; c->pen.color = k == 6 ? 0xFFFFFF : 0; }
  else if (k >= 10 && k <= 17) { c->font.kind = OB_FONT; c->font.height = -12; c->font.escape = 0; c->font.weight = 400; c->font.italic = 0; c->font.symbol = 0; strcpy(c->font.face, "Arial"); }
}
static void select_obj(M *m, u32 k)
{
  if (k & 0x80000000u) { stock(m, k); return; }
  if (k >= m->nobj) return;
  if (m->obj[k].kind == OB_PEN) m->dc.pen = m->obj[k];
  else if (m->obj[k].kind == OB_BRUSH) m->dc.brush = m->obj[k];
  else if (m->obj[k].kind == OB_FONT) m->dc.font = m->obj[k];
}
static void save_dc(M *m)
{
  if (m->sp < 16) { m->stack[m->sp++] = m->dc; buf_adds(&m->out, "q\n"); }
}
static void restore_dc(M *m, i32 rel)
{
  int to = rel < 0 ? m->sp + rel : rel - 1;
  if (to < 0 || to >= m->sp) return;
  while (m->sp > to) { m->sp--; buf_adds(&m->out, "Q\n"); }
  m->dc = m->stack[to];
}
static void clip(M *m, double l, double t, double r, double b)
{
  double ax, ay, bx, by;
  map_xy(m, l, t, &ax, &ay); map_xy(m, r, b, &bx, &by);
  buf_printf(&m->out, "%ld %ld %ld %ld re W n\n", clampl(ax < bx ? ax : bx), clampl(ay < by ? ay : by), clampl(ax < bx ? bx - ax : ax - bx), clampl(ay < by ? by - ay : ay - by));
}
static void font_name(Obj *o, const u8 *p, int wide, u32 room)
{
  u32 i, k = 0;
  for (i = 0; i < 32 && k < sizeof o->face - 1; i++) {
    u32 c = wide ? (i * 2 + 1 < room ? g16(p + i * 2) : 0) : (i < room ? p[i] : 0);
    if (!c) break;
    o->face[k++] = (char)(c < 128 ? c : '?');
  }
  o->face[k] = 0;
  o->symbol = !strcmp(o->face, "Symbol") || !strncmp(o->face, "Wingdings", 9) || !strncmp(o->face, "MT Extra", 8);
}
/* a free slot for a WMF object (the lowest) */
static Obj *wmf_slot(M *m)
{
  u32 i;
  for (i = 0; i < m->nobj; i++) if (m->obj[i].kind == OB_NONE) return &m->obj[i];
  return NULL;
}

/* the picture's size sane (a point to 4,000 points a side); the limit of the numbers written */
static int set_lim(M *m)
{
  if (!(m->Wout >= 100 && m->Wout <= 400000 && m->Hout >= 100 && m->Hout <= 400000)) return 0;
  lim = (m->Wout > m->Hout ? m->Wout : m->Hout) * 8;
  return 1;
}

/* ---- EMF */
static void emf_set_mapmode(M *m, int mode)
{
  DC *c = &m->dc;
  double pmx = m->devmm[0], pmy = m->devmm[1];
  c->mapmode = mode;
  switch (mode) {
  case 2: c->wex = c->wey = 10; c->vex = pmx; c->vey = -pmy; break;            /* LOMETRIC: 0.1 mm */
  case 3: c->wex = c->wey = 100; c->vex = pmx; c->vey = -pmy; break;           /* HIMETRIC */
  case 4: c->wex = c->wey = 100; c->vex = pmx * 25.4; c->vey = -pmy * 25.4; break;      /* LOENGLISH: 0.01 in */
  case 5: c->wex = c->wey = 1000; c->vex = pmx * 25.4; c->vey = -pmy * 25.4; break;     /* HIENGLISH */
  case 6: c->wex = c->wey = 1440; c->vex = pmx * 25.4; c->vey = -pmy * 25.4; break;     /* TWIPS */
  default: break;
  }
}
static void xf_mul(double *r, const double *a, const double *b)
{
  /* r = a then b */
  double t[6];
  t[0] = a[0] * b[0] + a[1] * b[2]; t[1] = a[0] * b[1] + a[1] * b[3];
  t[2] = a[2] * b[0] + a[3] * b[2]; t[3] = a[2] * b[1] + a[3] * b[3];
  t[4] = a[4] * b[0] + a[5] * b[2] + b[4]; t[5] = a[4] * b[1] + a[5] * b[3] + b[5];
  memcpy(r, t, sizeof t);
}
static void emf_points(M *m, const u8 *p, u32 n, int small, u32 cnt, double *x, double *y)
{
  u32 i;
  for (i = 0; i < cnt; i++) {
    if (small) { x[i] = s16(p + i * 4); y[i] = s16(p + i * 4 + 2); }
    else { x[i] = s32(p + i * 8); y[i] = s32(p + i * 8 + 4); }
  }
}
static void emf_record(M *m, u32 type, const u8 *r, u32 len)
{
  DC *c = &m->dc;
  const u8 *p = r + 8;
  u32 n = len - 8;
#define NEED(k) if (n < (u32)(k)) return
  switch (type) {
  case 2: case 3: case 4: case 5: case 6: case 85: case 86: case 87: case 88: case 89: {
    /* polygons, lines, Beziers (and their 16-bit forms) */
    int small = type >= 85, isz = small ? 4 : 8;
    u32 cnt, i;
    double *x, *y;
    NEED(20);
    cnt = g32(p + 16);
    if (!cnt || cnt > (n - 20) / isz) return;
    if (!(x = (double *)malloc(cnt * 2 * sizeof(double)))) return;
    y = x + cnt;
    emf_points(m, p + 20, n - 20, small, cnt, x, y);
    if (type == 2 || type == 85 || type == 5 || type == 88) {
      double ox, oy;
      u32 k = 0;
      if (type == 2 || type == 85) { map_xy(m, x[0], y[0], &ox, &oy); opt(m, ox, oy, "m"); k = 1; }
      else { map_xy(m, c->cx, c->cy, &ox, &oy); if (!m->inpath) opt(m, ox, oy, "m"); }
      for (; k + 3 <= cnt; k += 3) bezier(m, &ox, &oy, x + k, y + k);
      c->cx = x[cnt - 1]; c->cy = y[cnt - 1];
      paint(m, 0);
    } else if (type == 6 || type == 89) {
      if (!m->inpath) pt(m, c->cx, c->cy, "m");
      for (i = 0; i < cnt; i++) pt(m, x[i], y[i], "l");
      c->cx = x[cnt - 1]; c->cy = y[cnt - 1];
      paint(m, 0);
    } else {
      int closed = type == 3 || type == 86;
      for (i = 0; i < cnt; i += 2000) {
        u32 k = cnt - i > 2001 ? 2001 : cnt - i;
        poly(m, x + i, y + i, k, closed && cnt <= 2001);
        paint(m, closed);
        if (k < 2001) break;
      }
    }
    free(x);
    break;
  }
  case 7: case 8: case 90: case 91: {
    /* several polygons or lines */
    int small = type >= 90, isz = small ? 4 : 8;
    u32 np, cnt, i, at = 0;
    double *x, *y;
    NEED(24);
    np = g32(p + 16); cnt = g32(p + 20);
    if (!np || np > 100000 || n - 24 < np * 4 || !cnt || cnt > (n - 24 - np * 4) / isz) return;
    if (!(x = (double *)malloc(cnt * 2 * sizeof(double)))) return;
    y = x + cnt;
    emf_points(m, p + 24 + np * 4, n - 24 - np * 4, small, cnt, x, y);
    for (i = 0; i < np; i++) {
      u32 pc = g32(p + 24 + i * 4);
      if (pc > cnt - at) break;
      poly(m, x + at, y + at, pc, type == 8 || type == 91);
      at += pc;
      if (type == 7 || type == 90) paint(m, 0);
    }
    if (type == 8 || type == 91) paint(m, 1);
    free(x);
    break;
  }
  case 9: NEED(8); c->wex = s32(p); c->wey = s32(p + 4); break;
  case 10: NEED(8); c->wox = s32(p); c->woy = s32(p + 4); break;
  case 11: NEED(8); c->vex = s32(p); c->vey = s32(p + 4); break;
  case 12: NEED(8); c->vox = s32(p); c->voy = s32(p + 4); break;
  case 31: case 32: {
    /* scale the viewport's or window's extents: x num, x den, y num, y den */
    i32 a, b, e, f;
    NEED(16);
    a = s32(p); b = s32(p + 4); e = s32(p + 8); f = s32(p + 12);
    if (!b || !f) break;
    if (type == 31) { c->vex = c->vex * a / b; c->vey = c->vey * e / f; } else { c->wex = c->wex * a / b; c->wey = c->wey * e / f; }
    break;
  }
  case 17: NEED(4); emf_set_mapmode(m, (int)g32(p)); break;
  case 18: NEED(4); c->bkmode = (int)g32(p); break;
  case 19: NEED(4); c->polyfill = (int)g32(p); break;
  case 22: NEED(4); c->talign = (int)g32(p); break;
  case 24: NEED(4); c->textcolor = g32(p); break;
  case 25: NEED(4); c->bkcolor = g32(p); break;
  case 27: NEED(8); c->cx = s32(p); c->cy = s32(p + 4); if (m->inpath) pt(m, c->cx, c->cy, "m"); break;
  case 54: NEED(8);
    if (!m->inpath) pt(m, c->cx, c->cy, "m");
    c->cx = s32(p); c->cy = s32(p + 4);
    pt(m, c->cx, c->cy, "l");
    paint(m, 0);
    break;
  case 30: NEED(16); clip(m, s32(p), s32(p + 4), s32(p + 8), s32(p + 12)); break;
  case 33: save_dc(m); break;
  case 34: NEED(4); restore_dc(m, s32(p)); break;
  case 35: NEED(24); { int i; for (i = 0; i < 6; i++) c->xf[i] = f32(p + i * 4); } break;
  case 36: {
    double t[6];
    int i;
    u32 mode;
    NEED(28);
    for (i = 0; i < 6; i++) t[i] = f32(p + i * 4);
    mode = g32(p + 24);
    if (mode == 1) { memset(c->xf, 0, sizeof c->xf); c->xf[0] = c->xf[3] = 1; }
    else if (mode == 2) xf_mul(c->xf, t, c->xf);
    else if (mode == 3) xf_mul(c->xf, c->xf, t);
    else if (mode == 4) memcpy(c->xf, t, sizeof t);
    break;
  }
  case 37: NEED(4); select_obj(m, g32(p)); break;
  case 38: {
    u32 k;
    NEED(20);
    k = g32(p);
    if (k >= m->nobj) break;
    memset(&m->obj[k], 0, sizeof m->obj[k]);
    m->obj[k].kind = OB_PEN; m->obj[k].style = (u8)(g32(p + 4) & 15); m->obj[k].width = s32(p + 8); m->obj[k].color = g32(p + 16);
    break;
  }
  case 95: {
    u32 k;
    NEED(36);
    k = g32(p);
    if (k >= m->nobj) break;
    memset(&m->obj[k], 0, sizeof m->obj[k]);
    m->obj[k].kind = OB_PEN; m->obj[k].style = (u8)(g32(p + 20) & 15); m->obj[k].width = s32(p + 24); m->obj[k].color = g32(p + 32);
    if (g32(p + 28) == 1) m->obj[k].style = 5;               /* (a null brush: no pen) */
    if (!(g32(p + 20) & 0x10000)) m->obj[k].width = 0;        /* (a cosmetic pen: a pixel) */
    break;
  }
  case 39: {
    u32 k;
    NEED(16);
    k = g32(p);
    if (k >= m->nobj) break;
    memset(&m->obj[k], 0, sizeof m->obj[k]);
    m->obj[k].kind = OB_BRUSH; m->obj[k].style = (u8)g32(p + 4); m->obj[k].color = g32(p + 8);
    if (m->obj[k].style == 2) m->obj[k].style = 0;            /* (hatched: drawn solid in its colour) */
    break;
  }
  case 93: case 94: {
    u32 k;
    NEED(4);
    k = g32(p);
    if (k >= m->nobj) break;
    memset(&m->obj[k], 0, sizeof m->obj[k]);
    m->obj[k].kind = OB_BRUSH; m->obj[k].style = 5;
    break;
  }
  case 82: {
    u32 k;
    Obj *o;
    NEED(4 + 28 + 2);
    k = g32(p);
    if (k >= m->nobj) break;
    o = &m->obj[k];
    memset(o, 0, sizeof *o);
    o->kind = OB_FONT; o->height = s32(p + 4); o->escape = s32(p + 12); o->weight = s32(p + 20);
    o->italic = p[24]; o->underline = p[25]; o->strike = p[26];
    font_name(o, p + 32, 1, n - 32);
    if (p[27] == 2) o->symbol = 1;
    break;
  }
  case 40: NEED(4); if (g32(p) < m->nobj) m->obj[g32(p)].kind = OB_NONE; break;
  case 42: case 43: NEED(16);
    if (type == 42) ellipse(m, s32(p), s32(p + 4), s32(p + 8), s32(p + 12), 0, 0, 0, 0, 0);
    else rect(m, s32(p), s32(p + 4), s32(p + 8), s32(p + 12));
    paint(m, 1);
    break;
  case 44: NEED(24); roundrect(m, s32(p), s32(p + 4), s32(p + 8), s32(p + 12), s32(p + 16), s32(p + 20)); paint(m, 1); break;
  case 45: case 46: case 47: case 55: NEED(32);
    ellipse(m, s32(p), s32(p + 4), s32(p + 8), s32(p + 12), type == 46 ? 2 : type == 47 ? 3 : 1, s32(p + 16), s32(p + 20), s32(p + 24), s32(p + 28));
    paint(m, type == 46 || type == 47);
    break;
  case 59: buf_free(&m->path); buf_init(&m->path); m->inpath = 1; break;
  case 60: m->inpath = 0; break;
  case 61: if (m->inpath) buf_adds(&m->path, "h\n"); break;
  case 68: buf_free(&m->path); buf_init(&m->path); m->inpath = 0; break;
  case 62: case 63: case 64: {
    /* the path painted */
    int f = type != 64 && brush_on(m), s = type != 62 && pen_on(m);
    if (!m->path.len) break;
    buf_add(&m->out, m->path.data, m->path.len);
    if (f) set_brush(m);
    if (s) set_pen(m);
    buf_adds(&m->out, f && s ? (c->polyfill == 1 ? "B*\n" : "B\n") : f ? (c->polyfill == 1 ? "f*\n" : "f\n") : s ? "S\n" : "n\n");
    if (f || s) m->drawn = 1;
    buf_free(&m->path); buf_init(&m->path);
    break;
  }
  case 67:
    /* the path as the clip (its box) */
    if (m->path.len) { buf_add(&m->out, m->path.data, m->path.len); buf_adds(&m->out, "W n\n"); }
    buf_free(&m->path); buf_init(&m->path);
    break;
  case 83: case 84: {
    /* EXTTEXTOUTA/W: bounds, mode, scales, then the text's EMRTEXT */
    const u8 *t = p + 28;
    u32 nc, os, od, opts, i;
    u32 *cps;
    i32 *dx = NULL, rc[4];
    int step = 1;
    NEED(28 + 40);
    nc = g32(t + 8); os = g32(t + 12); opts = g32(t + 16); od = g32(t + 36);
    rc[0] = s32(t + 20); rc[1] = s32(t + 24); rc[2] = s32(t + 28); rc[3] = s32(t + 32);
    if (nc > 10000 || os > len || nc * (type == 84 ? 2 : 1) > len - os) { if (opts & 2) fill_rect_colour(m, rc[0], rc[1], rc[2], rc[3], c->bkcolor); break; }
    if (!(cps = (u32 *)malloc((nc ? nc : 1) * sizeof(u32)))) break;
    for (i = 0; i < nc; i++) cps[i] = type == 84 ? g16(r + os + i * 2) : r[os + i];
    if (opts & 0x2000) step = 2;
    if (od && od <= len && nc * 4 * step <= len - od) {
      if ((dx = (i32 *)malloc((nc ? nc : 1) * step * sizeof(i32)))) for (i = 0; i < nc * step; i++) dx[i] = s32(r + od + i * 4);
    }
    text(m, s32(t), s32(t + 4), cps, nc, dx, step, opts, rc);
    free(dx); free(cps);
    break;
  }
  case 76: case 77: case 114: {
    /* BITBLT, STRETCHBLT, ALPHABLEND: bounds, dest x y cx cy, rop, src x y, xform, bk, usage, bmi, bits[, src cx cy] */
    i32 xd, yd, cxd, cyd, xs, ys, cxs = 0, cys = 0;
    u32 rop, ob, cb, obits, cbits;
    NEED(16 + 16 + 4 + 8 + 24 + 8 + 16);
    xd = s32(p + 16); yd = s32(p + 20); cxd = s32(p + 24); cyd = s32(p + 28); rop = g32(p + 32);
    xs = s32(p + 36); ys = s32(p + 40);
    ob = g32(p + 76); cb = g32(p + 80); obits = g32(p + 84); cbits = g32(p + 88);
    if (type != 76 && n >= 100) { cxs = s32(p + 92); cys = s32(p + 96); }
    if (!cb) {
      /* no bitmap: the brush (PATCOPY), black or white over the box */
      if (rop == 0x00F00021 && brush_on(m)) fill_rect_colour(m, xd, yd, xd + cxd, yd + cyd, m->dc.brush.style >= 3 ? 0xC0C0C0 : m->dc.brush.color);
      else if (rop == 0x00000042) fill_rect_colour(m, xd, yd, xd + cxd, yd + cyd, 0);
      else if (rop == 0x00FF0062) fill_rect_colour(m, xd, yd, xd + cxd, yd + cyd, 0xFFFFFF);
      break;
    }
    if (type == 114 || (rop != 0x00CC0020 && rop != 0x00EE0086)) break;       /* (masks and blends: not drawn) */
    if (ob > len || cb > len - ob || obits > len || cbits > len - obits) break;
    if (type == 76) { cxs = cxd; cys = cyd; }
    dib(m, r + ob, cb, r + obits, cbits, xd, yd, cxd, cyd, xs, ys, cxs, cys);
    break;
  }
  case 81: {
    /* STRETCHDIBITS */
    i32 xd, yd, xs, ys, cxs, cys, cxd, cyd;
    u32 ob, cb, obits, cbits, rop;
    NEED(16 + 56);
    xd = s32(p + 16); yd = s32(p + 20); xs = s32(p + 24); ys = s32(p + 28); cxs = s32(p + 32); cys = s32(p + 36);
    ob = g32(p + 40); cb = g32(p + 44); obits = g32(p + 48); cbits = g32(p + 52); rop = g32(p + 60);
    cxd = s32(p + 64); cyd = s32(p + 68);
    if (rop != 0x00CC0020 && rop != 0x00EE0086) break;
    if (ob > len || cb > len - ob || obits > len || cbits > len - obits) break;
    dib(m, r + ob, cb, r + obits, cbits, xd, yd, cxd, cyd, xs, ys, cxs, cys);
    break;
  }
  case 80: {
    /* SETDIBITSTODEVICE: drawn at its own size */
    i32 xd, yd, xs, ys, cxs, cys;
    u32 ob, cb, obits, cbits;
    NEED(16 + 44);
    xd = s32(p + 16); yd = s32(p + 20); xs = s32(p + 24); ys = s32(p + 28); cxs = s32(p + 32); cys = s32(p + 36);
    ob = g32(p + 40); cb = g32(p + 44); obits = g32(p + 48); cbits = g32(p + 52);
    if (ob > len || cb > len - ob || obits > len || cbits > len - obits) break;
    dib(m, r + ob, cb, r + obits, cbits, xd, yd, cxs, cys, xs, ys, cxs, cys);
    break;
  }
  case 118: {
    /* GRADIENTFILL: rectangles or triangles, each filled with its corners' mean colour */
    u32 nv, nt, mode, i, k;
    NEED(28);
    nv = g32(p + 16); nt = g32(p + 20); mode = g32(p + 24);
    if (nv > 10000 || nt > 10000 || n - 28 < nv * 16 || (n - 28 - nv * 16) < nt * (mode == 2 ? 12 : 8)) break;
    for (i = 0; i < nt; i++) {
      const u8 *ix = p + 28 + nv * 16 + i * (mode == 2 ? 12 : 8);
      u32 v[3], col[3] = { 0, 0, 0 }, nn = mode == 2 ? 3 : 2;
      double x[3], y[3];
      for (k = 0; k < nn; k++) {
        v[k] = g32(ix + k * 4);
        if (v[k] >= nv) break;
        x[k] = s32(p + 28 + v[k] * 16); y[k] = s32(p + 28 + v[k] * 16 + 4);
        col[0] += g16(p + 28 + v[k] * 16 + 8) >> 8; col[1] += g16(p + 28 + v[k] * 16 + 10) >> 8; col[2] += g16(p + 28 + v[k] * 16 + 12) >> 8;
      }
      if (k < nn) continue;
      {
        u32 cc = (col[0] / nn) | (col[1] / nn) << 8 | (col[2] / nn) << 16;
        if (mode == 2) {
          int was = m->inpath;
          m->inpath = 0;
          poly(m, x, y, 3, 1); colour(&m->out, cc, "rg"); buf_adds(&m->out, "f\n");
          m->inpath = was; m->drawn = 1;
        } else fill_rect_colour(m, x[0], y[0], x[1], y[1], cc);
      }
    }
    break;
  }
  default: break;
  }
#undef NEED
}
static int emf_run(M *m)
{
  const u8 *d = m->d;
  u32 n = m->n, at, nh;
  i32 fl, ft, fr, fb, dw, dh, mw, mh;
  if (n < 88) return 0;
  fl = s32(d + 24); ft = s32(d + 28); fr = s32(d + 32); fb = s32(d + 36);
  nh = g16(d + 52);
  dw = s32(d + 72); dh = s32(d + 76); mw = s32(d + 80); mh = s32(d + 84);
  if (dw <= 0 || dh <= 0 || mw <= 0 || mh <= 0) { dw = 1024; dh = 768; mw = 320; mh = 240; }
  m->devmm[0] = (double)dw / mw; m->devmm[1] = (double)dh / mh;
  if (fr <= fl || fb <= ft) {
    /* no frame: the bounds (device pixels) */
    i32 bl = s32(d + 8), bt = s32(d + 12), br = s32(d + 16), bb = s32(d + 20);
    if (br <= bl || bb <= bt) return 0;
    m->F0x = bl; m->F0y = bt; m->Fw = br - bl + 1; m->Fh = bb - bt + 1;
    m->Wout = m->Fw / m->devmm[0] * 7200 / 25.4; m->Hout = m->Fh / m->devmm[1] * 7200 / 25.4;
  } else {
    m->F0x = fl / 100.0 * m->devmm[0]; m->F0y = ft / 100.0 * m->devmm[1];
    m->Fw = (fr - fl) / 100.0 * m->devmm[0]; m->Fh = (fb - ft) / 100.0 * m->devmm[1];
    m->Wout = (fr - fl) * 72.0 / 25.4; m->Hout = (fb - ft) * 72.0 / 25.4;
  }
  if (!set_lim(m)) return 0;
  m->nobj = nh > MAXOBJ ? MAXOBJ : nh ? nh : 1;
  for (at = 0; at + 8 <= n; ) {
    u32 type = g32(d + at), len = g32(d + at + 4);
    if (len < 8 || len > n - at || (len & 3)) break;
    if (type == 14) break;
    if (type != 1) emf_record(m, type, d + at, len);
    if (m->out.oom || m->out.len > MAXOUT) break;
    at += len;
  }
  return 1;
}

/* ---- WMF: parameters are 16-bit words, the last first */
static void wmf_record(M *m, u32 fn, const u8 *p, u32 n)
{
  DC *c = &m->dc;
#define NEED(k) if (n < (u32)(k)) return
#define W(i) s16(p + 2 * (i))
  switch (fn) {
  case 0x0103: NEED(2); c->mapmode = W(0); break;
  case 0x020B: NEED(4); c->woy = W(0); c->wox = W(1); break;
  case 0x020C: NEED(4); c->wey = W(0); c->wex = W(1); break;
  case 0x020F: NEED(4); c->woy += W(0); c->wox += W(1); break;
  case 0x0410: NEED(8); if (W(0) && W(2)) { c->wey = c->wey * W(1) / W(0); c->wex = c->wex * W(3) / W(2); } break;
  case 0x0209: NEED(4); c->textcolor = g32(p); break;
  case 0x0201: NEED(4); c->bkcolor = g32(p); break;
  case 0x0102: NEED(2); c->bkmode = W(0); break;
  case 0x0106: NEED(2); c->polyfill = W(0); break;
  case 0x012E: NEED(2); c->talign = (int)g16(p); break;
  case 0x02FA: { Obj *o = wmf_slot(m); NEED(10); if (!o) break; memset(o, 0, sizeof *o); o->kind = OB_PEN; o->style = (u8)(g16(p) & 15); o->width = W(1); o->color = g32(p + 6); break; }
  case 0x02FC: { Obj *o = wmf_slot(m); NEED(8); if (!o) break; memset(o, 0, sizeof *o); o->kind = OB_BRUSH; o->style = (u8)g16(p); o->color = g32(p + 2); if (o->style == 2) o->style = 0; break; }
  case 0x02FB: {
    Obj *o = wmf_slot(m);
    NEED(18);
    if (!o) break;
    memset(o, 0, sizeof *o);
    o->kind = OB_FONT; o->height = W(0); o->escape = W(2); o->weight = W(4); o->italic = p[10]; o->underline = p[11]; o->strike = p[12];
    font_name(o, p + 18, 0, n - 18);
    if (p[13] == 2) o->symbol = 1;
    break;
  }
  case 0x00F7: case 0x01F9: case 0x0142: case 0x06FF: { Obj *o = wmf_slot(m); if (o) { memset(o, 0, sizeof *o); o->kind = fn == 0x0142 || fn == 0x01F9 ? OB_BRUSH : OB_OTHER; o->style = 5; } break; }
  case 0x012D: NEED(2); select_obj(m, g16(p)); break;
  case 0x01F0: NEED(2); if (g16(p) < m->nobj) m->obj[g16(p)].kind = OB_NONE; break;
  case 0x0214: NEED(4); c->cy = W(0); c->cx = W(1); break;
  case 0x0213: NEED(4); pt(m, c->cx, c->cy, "m"); c->cy = W(0); c->cx = W(1); pt(m, c->cx, c->cy, "l"); paint(m, 0); break;
  case 0x0325: case 0x0324: {
    u32 cnt, i;
    double *x, *y;
    NEED(2);
    cnt = g16(p);
    if (!cnt || cnt > (n - 2) / 4) break;
    if (!(x = (double *)malloc(cnt * 2 * sizeof(double)))) break;
    y = x + cnt;
    for (i = 0; i < cnt; i++) { x[i] = s16(p + 2 + i * 4); y[i] = s16(p + 4 + i * 4); }
    poly(m, x, y, cnt, fn == 0x0324);
    paint(m, fn == 0x0324);
    free(x);
    break;
  }
  case 0x0538: {
    u32 np, i, tot = 0, at;
    double *x, *y;
    NEED(2);
    np = g16(p);
    if (!np || n < 2 + np * 2) break;
    for (i = 0; i < np; i++) tot += g16(p + 2 + i * 2);
    if (!tot || tot > (n - 2 - np * 2) / 4) break;
    if (!(x = (double *)malloc(tot * 2 * sizeof(double)))) break;
    y = x + tot;
    at = 2 + np * 2;
    for (i = 0; i < tot; i++) { x[i] = s16(p + at + i * 4); y[i] = s16(p + at + 2 + i * 4); }
    for (i = 0, at = 0; i < np; i++) { u32 k = g16(p + 2 + i * 2); poly(m, x + at, y + at, k, 1); at += k; }
    paint(m, 1);
    free(x);
    break;
  }
  case 0x041B: NEED(8); rect(m, W(3), W(2), W(1), W(0)); paint(m, 1); break;
  case 0x0418: NEED(8); ellipse(m, W(3), W(2), W(1), W(0), 0, 0, 0, 0, 0); paint(m, 1); break;
  case 0x061C: NEED(12); roundrect(m, W(5), W(4), W(3), W(2), W(1), W(0)); paint(m, 1); break;
  case 0x0817: case 0x081A: case 0x0830: NEED(16);
    ellipse(m, W(7), W(6), W(5), W(4), fn == 0x0830 ? 2 : fn == 0x081A ? 3 : 1, W(3), W(2), W(1), W(0));
    paint(m, fn != 0x0817);
    break;
  case 0x0416: NEED(8); clip(m, W(3), W(2), W(1), W(0)); break;
  case 0x001E: save_dc(m); break;
  case 0x0127: NEED(2); restore_dc(m, W(0)); break;
  case 0x0521: {
    u32 len, i, *cps;
    NEED(2);
    len = g16(p);
    if (n < 2 + ((len + 1) & ~1u) + 4) break;
    if (!(cps = (u32 *)malloc((len ? len : 1) * sizeof(u32)))) break;
    for (i = 0; i < len; i++) cps[i] = p[2 + i];
    text(m, s16(p + 2 + ((len + 1) & ~1u) + 2), s16(p + 2 + ((len + 1) & ~1u)), cps, len, NULL, 1, 0, NULL);
    free(cps);
    break;
  }
  case 0x0A32: {
    u32 len, opts, at = 8, i, *cps;
    i32 rc[4], *dx = NULL;
    NEED(8);
    len = g16(p + 4); opts = g16(p + 6);
    if (opts & 6) { NEED(16); rc[0] = W(4); rc[1] = W(5); rc[2] = W(6); rc[3] = W(7); at = 16; } else rc[0] = rc[1] = rc[2] = rc[3] = 0;
    if (n < at + len) break;
    if (!(cps = (u32 *)malloc((len ? len : 1) * sizeof(u32)))) break;
    for (i = 0; i < len; i++) cps[i] = p[at + i];
    at += (len + 1) & ~1u;
    if (len && n >= at + len * 2 && (dx = (i32 *)malloc(len * sizeof(i32)))) for (i = 0; i < len; i++) dx[i] = s16(p + at + i * 2);
    text(m, W(1), W(0), cps, len, dx, 1, opts, rc);
    free(dx); free(cps);
    break;
  }
  case 0x061D: {
    /* PATBLT: rop, h, w, y, x */
    u32 rop;
    NEED(12);
    rop = g32(p);
    if (rop == 0x00F00021 && brush_on(m)) fill_rect_colour(m, W(5), W(4), W(5) + W(3), W(4) + W(2), m->dc.brush.style >= 3 ? 0xC0C0C0 : m->dc.brush.color);
    else if (rop == 0x00000042) fill_rect_colour(m, W(5), W(4), W(5) + W(3), W(4) + W(2), 0);
    break;
  }
  case 0x0F43: {
    /* STRETCHDIB: rop, usage, src h w y x, dest h w y x, the DIB */
    u32 rop, hs;
    NEED(22 + 40);
    rop = g32(p);
    if (rop != 0x00CC0020 && rop != 0x00EE0086) break;
    hs = g32(p + 22);
    if (hs < 12 || hs > n - 22) break;
    {
      u32 bpp = hs >= 40 ? g16(p + 22 + 14) : g16(p + 22 + 10), ncol = hs >= 40 ? g32(p + 22 + 32) : 0, comp = hs >= 40 ? g32(p + 22 + 16) : 0, nb;
      if (bpp <= 8 && !ncol) ncol = 1u << bpp;
      if (comp == 3) ncol = 3;
      nb = hs + ncol * (hs >= 40 ? 4 : 3);
      if (nb > n - 22) break;
      dib(m, p + 22, nb, p + 22 + nb, n - 22 - nb, W(10), W(9), W(8), W(7), W(6), W(5), W(4), W(3));
    }
    break;
  }
  case 0x0B41: case 0x0940: {
    /* DIBSTRETCHBLT / DIBBITBLT with their bitmap */
    u32 rop, hs, at = fn == 0x0B41 ? 20 : 16;
    i32 xs, ys, ws, hsrc, xd, yd, wd, hd;
    NEED(at + 40);
    rop = g32(p);
    if (rop != 0x00CC0020 && rop != 0x00EE0086) break;
    if (fn == 0x0B41) { hsrc = W(2); ws = W(3); ys = W(4); xs = W(5); hd = W(6); wd = W(7); yd = W(8); xd = W(9); }
    else { ys = W(2); xs = W(3); hd = W(4); wd = W(5); yd = W(6); xd = W(7); hsrc = hd; ws = wd; }
    hs = g32(p + at);
    if (hs < 12 || hs > n - at) break;
    {
      u32 bpp = hs >= 40 ? g16(p + at + 14) : g16(p + at + 10), ncol = hs >= 40 ? g32(p + at + 32) : 0, comp = hs >= 40 ? g32(p + at + 16) : 0, nb;
      if (bpp <= 8 && !ncol) ncol = 1u << bpp;
      if (comp == 3) ncol = 3;
      nb = hs + ncol * (hs >= 40 ? 4 : 3);
      if (nb > n - at) break;
      dib(m, p + at, nb, p + at + nb, n - at - nb, xd, yd, wd, hd, xs, ys, ws, hsrc);
    }
    break;
  }
  default: break;
  }
#undef W
#undef NEED
}
static int wmf_run(M *m)
{
  const u8 *d = m->d;
  u32 n = m->n, at = 0, nobj;
  double inch = 1440, bl = 0, bt = 0, br = 0, bb = 0;
  int placeable = 0;
  if (n >= 22 && g32(d) == 0x9AC6CDD7) {
    placeable = 1;
    bl = s16(d + 6); bt = s16(d + 8); br = s16(d + 10); bb = s16(d + 12);
    inch = g16(d + 14) ? (long)g16(d + 14) : 1440;
    at = 22;
  }
  if (n < at + 18) return 0;
  nobj = g16(d + at + 10);
  m->nobj = nobj > MAXOBJ ? MAXOBJ : nobj;
  at += g16(d + at + 2) * 2;
  if (at < 18 || at > n) return 0;
  if (!placeable) {
    /* the window the drawing sets first is its box */
    u32 k = at;
    int got = 0;
    while (k + 6 <= n && got != 3) {
      u32 sz = g32(d + k) * 2, fn = g16(d + k + 4);
      if (sz < 6 || sz > n - k) break;
      if (fn == 0x020B && sz >= 10) { bt = s16(d + k + 6); bl = s16(d + k + 8); got |= 1; }
      if (fn == 0x020C && sz >= 10) { bb = bt + s16(d + k + 6); br = bl + s16(d + k + 8); got |= 2; }
      if (!fn) break;
      k += sz;
    }
    if (!(got & 2)) return 0;
    inch = 1440;
  }
  if (br == bl || bb == bt) return 0;
  m->dc.wox = bl; m->dc.woy = bt; m->dc.wex = br - bl; m->dc.wey = bb - bt;
  m->Wout = (br > bl ? br - bl : bl - br) * 7200 / inch; m->Hout = (bb > bt ? bb - bt : bt - bb) * 7200 / inch;
  if (!set_lim(m)) return 0;
  while (at + 6 <= n) {
    u32 sz = g32(d + at) * 2, fn = g16(d + at + 4);
    if (sz < 6 || sz > n - at || !fn) break;
    wmf_record(m, fn, d + at + 6, sz - 6);
    if (m->out.oom || m->out.len > MAXOUT) break;
    at += sz;
  }
  return 1;
}

int mf_kind(const u8 *d, u32 n)
{
  if (n >= 88 && g32(d) == 1 && g32(d + 40) == 0x464D4520) return MF_EMF;
  if (n >= 40 && g32(d) == 0x9AC6CDD7 && (g16(d + 22) == 1 || g16(d + 22) == 2) && g16(d + 24) == 9) return MF_WMF;
  if (n >= 18 && (g16(d) == 1 || g16(d) == 2) && g16(d + 2) == 9 && (g16(d + 4) == 0x0300 || g16(d + 4) == 0x0100)) return MF_WMF;
  return MF_NONE;
}
int mf_size(const u8 *d, u32 n, i32 *cx, i32 *cy)
{
  int k = mf_kind(d, n);
  *cx = *cy = 0;
  if (k == MF_EMF) {
    i32 fl = s32(d + 24), ft = s32(d + 28), fr = s32(d + 32), fb = s32(d + 36);
    if (fr <= fl || fb <= ft) return 0;
    *cx = (i32)((long long)(fr - fl) * 1440 / 2540); *cy = (i32)((long long)(fb - ft) * 1440 / 2540);
    return 1;
  }
  if (k == MF_WMF && g32(d) == 0x9AC6CDD7) {
    i32 w = s16(d + 10) - s16(d + 6), h = s16(d + 12) - s16(d + 8), inch = (i32)g16(d + 14);
    if (w < 0) w = -w;
    if (h < 0) h = -h;
    if (!inch || !w || !h) return 0;
    *cx = (i32)((long long)w * 1440 / inch); *cy = (i32)((long long)h * 1440 / inch);
    return 1;
  }
  return 0;
}
u8 *mf_to_png(const u8 *d, u32 n, FontSet *fs, u32 maxpx, size_t *len, u32 *pw, u32 *ph)
{
  M *m;
  int kind = mf_kind(d, n), ok, i, dpi;
  u8 *rgb = NULL, *png = NULL;
  u32 w = 0, h = 0;
  *len = 0; *pw = *ph = 0;
  if (chart_nofp) return NULL;            /* (no mathieeedoubbas.library on the Amiga: no doubles) */
  if (!kind || !(m = (M *)calloc(1, sizeof(M)))) return NULL;
  m->d = d; m->n = n; m->fs = fs; m->wmf = kind == MF_WMF;
  buf_init(&m->out); buf_init(&m->path);
  dc_default(m);
  buf_adds(&m->out, "0.01 0 0 0.01 0 0 cm\n");
  lim = 1e6;
  ok = m->wmf ? wmf_run(m) : emf_run(m);
  while (m->sp) { m->sp--; buf_adds(&m->out, "Q\n"); }
  if (ok && m->drawn && !m->out.oom && m->Wout > 0 && m->Hout > 0) {
    /* the resolution: at most 150 dpi, the longer side at most maxpx */
    double big = m->Wout > m->Hout ? m->Wout : m->Hout;
    RFont rf[MAXFONT];
    const Image *ip[MAXIMG];
    i32 twx = (i32)(m->Wout / 5 + 0.5), twy = (i32)(m->Hout / 5 + 0.5);
    dpi = (int)((double)(long)maxpx * 7200 / big);
    if (dpi > 150) dpi = 150;
    if (dpi < 18) dpi = 18;
    for (i = 0; i < m->nfaces; i++) { rf[i].face = m->faces[i]; rf[i].simple = 0; }
    for (i = 0; i < m->nimgs; i++) ip[i] = &m->imgs[i];
    if (twx > 0 && twy > 0 && (rgb = raster_page(m->out.data, m->out.len, twx, twy, dpi, rf, m->nfaces, ip, m->nimgs, &w, &h))) {
      Buf pb;
      buf_init(&pb);
      if (png_encode(&pb, rgb, w, h, dpi) && !pb.oom) { png = (u8 *)pb.data; *len = pb.len; *pw = w; *ph = h; }
      else buf_free(&pb);
      free(rgb);
    }
  }
  for (i = 0; i < m->nimgs; i++) free(m->imgs[i].data);
  buf_free(&m->out); buf_free(&m->path);
  free(m);
  return png;
}

u8 *mf_convert(u8 *data, u32 *len, i32 *cx, i32 *cy)
{
  size_t pl;
  u32 w, h;
  i32 fx, fy;
  u8 *png;
  if (!data || chart_nofp || !mf_kind(data, *len)) return data;
  if (!mf_size(data, *len, &fx, &fy)) fx = fy = 0;
  if (!(png = mf_to_png(data, *len, mf_fonts, 800, &pl, &w, &h))) return data;
  if (!fx || !fy) { fx = (i32)w * 15; fy = (i32)h * 15; }
  if (cx && *cx <= 0) *cx = fx;
  if (cy && *cy <= 0) *cy = fy;
  free(data);
  *len = (u32)pl;
  return png;
}
u8 *mf_dib_bmp(const u8 *dib, u32 n, u32 *len)
{
  u32 hs, bpp, ncol = 0, comp = 0, off, sz;
  u8 *f;
  if (n < 12) return NULL;
  hs = g32(dib);
  if (hs != 12 && (hs < 40 || hs > 124)) return NULL;
  if (hs == 12) bpp = g16(dib + 10);
  else { bpp = g16(dib + 14); comp = g32(dib + 16); ncol = n >= 36 ? g32(dib + 32) : 0; }
  if (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 16 && bpp != 24 && bpp != 32) return NULL;
  if (bpp <= 8 && (!ncol || ncol > 256)) ncol = 1u << bpp;
  if (bpp > 8 && ncol > 256) ncol = 0;
  if (comp == 3 && hs == 40) ncol += 3;
  off = 14 + hs + ncol * (hs == 12 ? 3 : 4);
  if (off - 14 > n) return NULL;
  sz = 14 + n;
  if (!(f = (u8 *)malloc(sz))) return NULL;
  f[0] = 'B'; f[1] = 'M';
  f[2] = (u8)sz; f[3] = (u8)(sz >> 8); f[4] = (u8)(sz >> 16); f[5] = (u8)(sz >> 24);
  memset(f + 6, 0, 4);
  f[10] = (u8)off; f[11] = (u8)(off >> 8); f[12] = (u8)(off >> 16); f[13] = 0;
  memcpy(f + 14, dib, n);
  *len = sz;
  return f;
}
