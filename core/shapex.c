/*
 * shapex.c - see objfx.h: more of Word's preset shapes (WP18), as outlines of points like
 * layout.c's shape_points (curves as short straight pieces), their DrawingML names and labels, and
 * the icon library's drawings in Quill's icon language. The shapes follow Word's default
 * adjustments (presetShapeDefinitions.xml), approximated; the icons are Quill's own.
 */
#include <stdlib.h>
#include <string.h>
#include "objfx.h"
#include "layout.h"

typedef struct { const char *prst, *label; } ShxName;
static const ShxName names[SHX_END - SHX_FIRST] = {
  { "heptagon", "Heptagon" }, { "decagon", "Decagon" }, { "dodecagon", "Dodecagon" }, { "teardrop", "Teardrop" },
  { "pie", "Partial Circle" }, { "chord", "Chord" }, { "round2SameRect", "Round Same Side Corner Rectangle" },
  { "round2DiagRect", "Round Diagonal Corner Rectangle" }, { "snip1Rect", "Snip Single Corner Rectangle" },
  { "snip2DiagRect", "Snip Diagonal Corner Rectangle" }, { "plaque", "Plaque" }, { "moon", "Moon" },
  { "lightningBolt", "Lightning Bolt" }, { "cloud", "Cloud" }, { "corner", "L-Shape" }, { "diagStripe", "Diagonal Stripe" },
  { "halfFrame", "Half Frame" }, { "wave", "Wave" }, { "doubleWave", "Double Wave" }, { "foldedCorner", "Folded Corner" },
  { "leftRightArrow", "Left-Right Arrow" }, { "upDownArrow", "Up-Down Arrow" }, { "quadArrow", "Quad Arrow" },
  { "leftRightUpArrow", "Left-Right-Up Arrow" }, { "bentArrow", "Bent Arrow" }, { "uturnArrow", "U-Turn Arrow" },
  { "leftUpArrow", "Left-Up Arrow" }, { "bentUpArrow", "Bent-Up Arrow" }, { "notchedRightArrow", "Notched Right Arrow" },
  { "rightArrowCallout", "Right Arrow Callout" }, { "leftArrowCallout", "Left Arrow Callout" },
  { "upArrowCallout", "Up Arrow Callout" }, { "downArrowCallout", "Down Arrow Callout" },
  { "leftRightArrowCallout", "Left-Right Arrow Callout" },
  { "flowChartProcess", "Flowchart: Process" }, { "flowChartAlternateProcess", "Flowchart: Alternate Process" },
  { "flowChartDecision", "Flowchart: Decision" }, { "flowChartInputOutput", "Flowchart: Data" },
  { "flowChartPredefinedProcess", "Flowchart: Predefined Process" }, { "flowChartDocument", "Flowchart: Document" },
  { "flowChartMultidocument", "Flowchart: Multidocument" }, { "flowChartTerminator", "Flowchart: Terminator" },
  { "flowChartPreparation", "Flowchart: Preparation" }, { "flowChartManualInput", "Flowchart: Manual Input" },
  { "flowChartManualOperation", "Flowchart: Manual Operation" }, { "flowChartConnector", "Flowchart: Connector" },
  { "flowChartOffpageConnector", "Flowchart: Off-page Connector" }, { "flowChartPunchedCard", "Flowchart: Card" },
  { "flowChartPunchedTape", "Flowchart: Punched Tape" }, { "flowChartCollate", "Flowchart: Collate" },
  { "flowChartSort", "Flowchart: Sort" }, { "flowChartExtract", "Flowchart: Extract" }, { "flowChartMerge", "Flowchart: Merge" },
  { "flowChartDelay", "Flowchart: Delay" }, { "flowChartDisplay", "Flowchart: Display" },
  { "flowChartOnlineStorage", "Flowchart: Stored Data" },
  { "wedgeRoundRectCallout", "Speech Bubble: Rectangle with Corners Rounded" }, { "wedgeEllipseCallout", "Speech Bubble: Oval" },
  { "cloudCallout", "Thought Bubble: Cloud" },
  { "star6", "Star: 6 Points" }, { "star7", "Star: 7 Points" }, { "star8", "Star: 8 Points" }, { "star10", "Star: 10 Points" },
  { "star12", "Star: 12 Points" }, { "star16", "Star: 16 Points" }, { "star24", "Star: 24 Points" }, { "star32", "Star: 32 Points" },
  { "irregularSeal1", "Explosion: 8 Points" }, { "irregularSeal2", "Explosion: 14 Points" },
  { NULL, "Icon" },
  { "cube", "Cube" }, { "can", "Cylinder" }, { "smileyFace", "Smiley Face" }, { "bevel", "Bevel" },
  { "flowChartMagneticDisk", "Flowchart: Magnetic Disk" }, { "flowChartMagneticDrum", "Flowchart: Direct Access Storage" },
  { "flowChartOr", "Flowchart: Or" }, { "flowChartSummingJunction", "Flowchart: Summing Junction" },
  { "flowChartInternalStorage", "Flowchart: Internal Storage" }, { "leftBracket", "Left Bracket" }, { "rightBracket", "Right Bracket" },
  { "leftBrace", "Left Brace" }, { "rightBrace", "Right Brace" }, { "arc", "Arc" }, { "blockArc", "Block Arc" }, { "frame", "Frame" },
  { "donut", "Donut" },
  { NULL, "Connector: Elbow" }, { NULL, "Connector: Elbow Arrow" }, { NULL, "Connector: Curved" }, { NULL, "Connector: Curved Arrow" },
  { "mathPlus", "Plus Sign" }, { "mathMinus", "Minus Sign" }, { "mathMultiply", "Multiplication Sign" }, { "mathDivide", "Division Sign" },
  { "snip2SameRect", "Rectangle: Top Corners Snipped" }, { "snipRoundRect", "Rectangle: Top Corners One Rounded and One Snipped" },
  { "round1Rect", "Rectangle: Single Corner Rounded" }, { "nonIsoscelesTrapezoid", "Trapezoid: Non-Isosceles" }, { "pieWedge", "Pie Wedge" },
  { "flowChartOfflineStorage", "Flowchart: Offline Storage" }, { "flowChartMagneticTape", "Flowchart: Sequential Access Storage" },
  { "lineInv", "Line: Inverse" }, { "chartX", "Chart: X" }, { "chartPlus", "Chart: Plus" }, { "chartStar", "Chart: Star" },
  { "actionButtonBlank", "Action Button: Blank" }, { "actionButtonHome", "Action Button: Go Home" }, { "actionButtonHelp", "Action Button: Help" },
  { "actionButtonInformation", "Action Button: Get Information" }, { "actionButtonForwardNext", "Action Button: Go Forward or Next" },
  { "actionButtonBackPrevious", "Action Button: Go Back or Previous" }, { "actionButtonBeginning", "Action Button: Go to Beginning" },
  { "actionButtonEnd", "Action Button: Go to End" }, { "actionButtonReturn", "Action Button: Return" },
  { "actionButtonDocument", "Action Button: Document" }, { "actionButtonSound", "Action Button: Sound" }, { "actionButtonMovie", "Action Button: Video" },
  { "callout1", "Callout: Line" }, { "callout2", "Callout: Bent Line" }, { "callout3", "Callout: Double Bent Line" },
  { "borderCallout1", "Callout: Line with Border" }, { "borderCallout2", "Callout: Bent Line with Border" }, { "borderCallout3", "Callout: Double Bent Line with Border" },
  { "accentCallout1", "Callout: Line with Accent Bar" }, { "accentCallout2", "Callout: Bent Line with Accent Bar" }, { "accentCallout3", "Callout: Double Bent Line with Accent Bar" },
  { "accentBorderCallout1", "Callout: Line with Border and Accent Bar" }, { "accentBorderCallout2", "Callout: Bent Line with Border and Accent Bar" },
  { "accentBorderCallout3", "Callout: Double Bent Line with Border and Accent Bar" },
  { "gear6", "Gear: 6 Teeth" }, { "gear9", "Gear: 9 Teeth" }, { "stripedRightArrow", "Arrow: Striped Right" },
  { "upDownArrowCallout", "Callout: Up-Down Arrow" }, { "quadArrowCallout", "Callout: Quad Arrow" },
  { "curvedRightArrow", "Arrow: Curved Right" }, { "curvedLeftArrow", "Arrow: Curved Left" }, { "curvedUpArrow", "Arrow: Curved Up" },
  { "curvedDownArrow", "Arrow: Curved Down" }, { "circularArrow", "Arrow: Circular" }, { "leftCircularArrow", "Arrow: Circular Left" },
  { "leftRightCircularArrow", "Arrow: Circular Left and Right" }, { "swooshArrow", "Arrow: Swoosh" }, { "sun", "Sun" },
  { "bracketPair", "Double Bracket" }, { "bracePair", "Double Brace" }, { "ribbon", "Ribbon: Tilted Down" }, { "ribbon2", "Ribbon: Tilted Up" },
  { "ellipseRibbon", "Ribbon: Curved and Tilted Down" }, { "ellipseRibbon2", "Ribbon: Curved and Tilted Up" },
  { "leftRightRibbon", "Ribbon: Left and Right" }, { "verticalScroll", "Scroll: Vertical" }, { "horizontalScroll", "Scroll: Horizontal" },
  { "funnel", "Funnel" } };
const char *const shapex_category[SC_N] = { "Basic Shapes", "Block Arrows", "Flowchart", "Callouts", "Stars and Banners" };
static const u8 cat_first[SC_N + 1] = { SHX_HEPTAGON, SHX_LRARROW, SHX_FC_PROCESS, SHX_ROUNDCALLOUT, SHX_STAR6, SHX_ICON };
void shapex_range(int cat, int *first, int *end)
{
  if (cat < 0 || cat >= SC_N) { *first = *end = SHX_FIRST; return; }
  *first = cat_first[cat]; *end = cat_first[cat + 1];
}
const char *shapex_label(int shape) { return shape >= SHX_FIRST && shape < SHX_END ? names[shape - SHX_FIRST].label : "Shape"; }
const char *shapex_prst(int shape) { return shape >= SHX_FIRST && shape < SHX_END ? names[shape - SHX_FIRST].prst : NULL; }
/* see objfx.h */
int shapex_list(int cat, int *ids, int max)
{
  static const u8 basic[] = { SHX_CUBE, SHX_CAN, SHX_SMILEY, SHX_BEVEL, SHX_FRAME, SHX_DONUT, SHX_BLOCKARC, SHX_ARC,
                              SHX_LBRACKET, SHX_RBRACKET, SHX_LBRACE, SHX_RBRACE, SHX_SNIP2SAME, SHX_SNIPROUND, SHX_ROUND1, SHX_NONISO,
                              SHX_PIEWEDGE, SHX_GEAR6, SHX_GEAR9, SHX_CHARTX, SHX_CHARTPLUS, SHX_CHARTSTAR,
                              SHX_MPLUS, SHX_MMINUS, SHX_MMULT, SHX_MDIV, SHX_LINEINV,
                              SHX_CONN_ELBOW, SHX_CONN_ELBOWARROW, SHX_CONN_CURVED, SHX_CONN_CURVEDARROW,
                              SHX_AB_BLANK, SHX_AB_HOME, SHX_AB_HELP, SHX_AB_INFO, SHX_AB_FORWARD, SHX_AB_BACK, SHX_AB_BEGIN, SHX_AB_END,
                              SHX_AB_RETURN, SHX_AB_DOC, SHX_AB_SOUND, SHX_AB_MOVIE, SHX_SUN, SHX_BRACKETPAIR, SHX_BRACEPAIR, SHX_FUNNEL, 0 };
  static const u8 arrows[] = { SHX_STRIPED, SHX_UDARROWCALL, SHX_QUADARROWCALL, SHX_CURVEDR, SHX_CURVEDL, SHX_CURVEDU, SHX_CURVEDD,
                               SHX_CIRCARROW, SHX_LCIRCARROW, SHX_LRCIRCARROW, SHX_SWOOSH, 0 };
  static const u8 stars[] = { SHX_RIBBON, SHX_RIBBON2, SHX_ERIBBON, SHX_ERIBBON2, SHX_LRRIBBON, SHX_VSCROLL, SHX_HSCROLL, 0 };
  static const u8 flow[] = { SHX_FC_INTERNAL, SHX_FC_DISK, SHX_FC_DRUM, SHX_FC_OR, SHX_FC_SUMMING, SHX_FC_OFFLINE, SHX_FC_MTAPE, 0 };
  static const u8 callouts[] = { SHX_CALL1, SHX_CALL2, SHX_CALL3, SHX_BCALL1, SHX_BCALL2, SHX_BCALL3, SHX_ACALL1, SHX_ACALL2, SHX_ACALL3,
                                 SHX_ABCALL1, SHX_ABCALL2, SHX_ABCALL3, 0 };
  int first, end, n = 0, k;
  const u8 *more = cat == SC_BASIC ? basic : cat == SC_FLOW ? flow : cat == SC_ARROWS ? arrows : cat == SC_CALLOUTS ? callouts : cat == SC_STARS ? stars : NULL;
  shapex_range(cat, &first, &end);
  for (k = first; k < end && n < max; k++) ids[n++] = k;
  for (k = 0; more && more[k] && n < max; k++) ids[n++] = more[k];
  return n;
}
int shapex_from_prst(const char *prst)
{
  int k;
  if (!prst) return -1;
  for (k = 0; k < SHX_END - SHX_FIRST; k++) if (names[k].prst && !strcmp(prst, names[k].prst)) return SHX_FIRST + k;
  /* Word's other names for shapes Quill has */
  if (!strcmp(prst, "flowChartPunchedCard")) return SHX_FC_CARD;
  return -1;
}

#define PT(X, Y) do { if (n < max) { xy[2 * n] = (i32)(X); xy[2 * n + 1] = (i32)(Y); n++; } } while (0)
#define MIN2(a, b) ((a) < (b) ? (a) : (b))
/* points of an ellipse arc round (cx, cy), radii rx, ry, from angle a0 to a1 (tenths of a degree,
   clockwise on the page from the right; a1 < a0 goes the other way) in steps */
static u32 arc(i32 *xy, u32 n, u32 max, long cx, long cy, long rx, long ry, int a0, int a1, int steps)
{
  int i;
  for (i = 0; i <= steps; i++) {
    int a = a0 + (int)((long)(a1 - a0) * i / steps);
    PT(cx + rx * icos(a) / TRIG_ONE, cy + ry * isin(a) / TRIG_ONE);
  }
  return n;
}
/* a star or polygon: m points from the top, every other one at ratio (per thousand) of the radius,
   stretched over the box */
static u32 star(i32 *xy, u32 max, i32 w, i32 h, int m, int ratio)
{
  u32 n = 0;
  int i;
  for (i = 0; i < 2 * m; i++) {
    int a = 2700 + (int)(1800L * i / m);
    long r = i & 1 ? ratio : 1000;
    PT(w / 2 + (long)w / 2 * r / 1000 * icos(a) / TRIG_ONE, h / 2 + (long)h / 2 * r / 1000 * isin(a) / TRIG_ONE);
  }
  return n;
}
/* a regular polygon of m sides from the top, stretched so it fills the box */
static u32 regular(i32 *xy, u32 max, i32 w, i32 h, int m)
{
  i32 px[16], py[16], x0 = 0x7FFFFFFF, x1 = -0x7FFFFFFF, y0 = 0x7FFFFFFF, y1 = -0x7FFFFFFF;
  u32 n = 0;
  int i;
  for (i = 0; i < m; i++) {
    int a = 2700 + (int)(3600L * i / m);
    px[i] = icos(a); py[i] = isin(a);
    if (px[i] < x0) x0 = px[i];
    if (px[i] > x1) x1 = px[i];
    if (py[i] < y0) y0 = py[i];
    if (py[i] > y1) y1 = py[i];
  }
  for (i = 0; i < m; i++) PT((long long)(px[i] - x0) * w / (x1 - x0), (long long)(py[i] - y0) * h / (y1 - y0));
  return n;
}
/* points in a 21600 x 21600 space stretched over the box */
static u32 table(i32 *xy, u32 max, i32 w, i32 h, const i32 *t, int m)
{
  u32 n = 0;
  int i;
  for (i = 0; i < m; i++) PT((long long)t[2 * i] * w / 21600, (long long)t[2 * i + 1] * h / 21600);
  return n;
}
/* a cloud: an ellipse with bumps (the radius 88-100 per cent), stretched over the box */
static u32 cloud(i32 *xy, u32 n, u32 max, i32 w, i32 h)
{
  int i;
  for (i = 0; i < 72; i++) {
    int a = i * 50, b = (i * 50 * 9 / 2) % 3600;
    long r = 880 + 120L * (isin(b) < 0 ? -isin(b) : isin(b)) / TRIG_ONE;
    PT(w / 2 + (long)w / 2 * r / 1000 * icos(a) / TRIG_ONE, h / 2 + (long)h / 2 * r / 1000 * isin(a) / TRIG_ONE);
  }
  return n;
}
/* a wavy edge from x0 to x1 (either way) about y, amplitude amp, periods half-waves */
static u32 wavy(i32 *xy, u32 n, u32 max, i32 x0, i32 x1, i32 y, i32 amp, int periods)
{
  int i;
  for (i = 0; i <= 16; i++) PT(x0 + (long)(x1 - x0) * i / 16, y + (long)amp * isin(i * 1800 * periods / 16) / TRIG_ONE);
  return n;
}

static const i32 bolt[] = { 8472, 0, 12860, 6080, 11050, 6797, 16577, 12007, 14767, 12877, 21600, 21600, 10012, 14915, 12222, 13987,
                            5022, 9705, 7602, 8382, 0, 3890 };
static const i32 seal1[] = { 10800, 5800, 14522, 0, 14155, 5325, 18380, 4457, 16702, 7315, 21097, 8137, 17607, 10475, 21600, 13290,
                             16837, 12942, 18145, 18095, 14020, 14457, 13247, 19737, 10532, 14935, 8485, 21600, 7715, 15627, 4762, 17617,
                             5667, 13937, 135, 14587, 3722, 11775, 0, 8615, 4627, 7617, 370, 2295, 7312, 6320, 8352, 2295 };
static const i32 seal2[] = { 11462, 4342, 14790, 0, 14525, 5777, 18007, 3172, 16380, 6532, 21600, 6645, 16985, 9402, 18270, 11290,
                             16380, 12310, 18877, 15632, 14640, 14350, 14942, 17370, 12180, 15935, 11612, 18842, 9872, 17370, 8700, 19712,
                             7527, 18125, 4917, 21600, 4805, 18240, 1285, 17825, 3330, 15370, 0, 12877, 3935, 11592, 1172, 8270,
                             5372, 7817, 4502, 3625, 8550, 6382, 9722, 1887 };

static long isqrt_l(long long v)
{
  long long r = v > 1 ? v / 2 : v;
  int k;
  if (v <= 0) return 0;
  for (k = 0; k < 40 && r > 0; k++) { long long q = (r + v / r) / 2; if (q >= r) break; r = q; }
  return (long)r;
}
u32 shapex_points(int shape, i32 w, i32 h, i32 *xy, u32 max, int *closed)
{
  u32 n = 0;
  i32 s = MIN2(w, h), r = s / 6, t, hw, hl, cx = w / 2, cy = h / 2;
  *closed = 1;
  switch (shape) {
  case SHX_HEPTAGON: return regular(xy, max, w, h, 7);
  case SHX_DECAGON: return regular(xy, max, w, h, 10);
  case SHX_DODECAGON: return regular(xy, max, w, h, 12);
  case SHX_TEARDROP: n = arc(xy, n, max, cx, cy, cx, cy, 0, 2700, 24); PT(w, 0); break;
  case SHX_PIE: PT(cx, cy); n = arc(xy, n, max, cx, cy, cx, cy, 0, 2700, 24); break;
  case SHX_CHORD: n = arc(xy, n, max, cx, cy, cx, cy, 450, 2700, 24); break;
  case SHX_ROUND2SAME:
    n = arc(xy, n, max, w - r, r, r, r, 2700, 3600, 6); PT(w, h); PT(0, h); n = arc(xy, n, max, r, r, r, r, 1800, 2700, 6); break;
  case SHX_ROUND2DIAG:
    PT(w, 0); n = arc(xy, n, max, w - r, h - r, r, r, 0, 900, 6); PT(0, h); n = arc(xy, n, max, r, r, r, r, 1800, 2700, 6); break;
  case SHX_SNIP1: PT(0, 0); PT(w - r, 0); PT(w, r); PT(w, h); PT(0, h); break;
  case SHX_SNIP2DIAG: PT(0, 0); PT(w - r, 0); PT(w, r); PT(w, h); PT(r, h); PT(0, h - r); break;
  case SHX_PLAQUE:
    PT(r, 0); PT(w - r, 0); n = arc(xy, n, max, w, 0, r, r, 1800, 900, 6); PT(w, h - r); n = arc(xy, n, max, w, h, r, r, 2700, 1800, 6);
    PT(r, h); n = arc(xy, n, max, 0, h, r, r, 0, -900, 6); PT(0, r); n = arc(xy, n, max, 0, 0, r, r, 900, 0, 6); break;
  case SHX_MOON: n = arc(xy, n, max, w, cy, w, cy, 2700, 900, 24); n = arc(xy, n, max, w, cy, w / 2, cy, 900, 2700, 24); break;
  case SHX_LIGHTNING: return table(xy, max, w, h, bolt, 11);
  case SHX_CLOUD: case SHX_CLOUDCALLOUT: return cloud(xy, 0, max, w, h);
  case SHX_CORNER: t = s / 2; PT(0, 0); PT(t, 0); PT(t, h - t); PT(w, h - t); PT(w, h); PT(0, h); break;
  case SHX_DIAGSTRIPE: PT(w / 2, 0); PT(w, 0); PT(0, h); PT(0, h / 2); break;
  case SHX_HALFFRAME: t = s / 3; PT(0, 0); PT(w, 0); PT(w - t, t); PT(t, t); PT(t, h - t); PT(0, h); break;
  case SHX_WAVE: case SHX_DOUBLEWAVE: case SHX_FC_TAPE: {
    int per = shape == SHX_DOUBLEWAVE ? 4 : 2;
    i32 a = h / 8;
    n = wavy(xy, n, max, 0, w, a, a, per); n = wavy(xy, n, max, w, 0, h - a, -a, per);
    break; }
  case SHX_FOLDED: PT(0, 0); PT(w, 0); PT(w, h - r); PT(w - r, h); PT(0, h); break;
  case SHX_LRARROW: hl = MIN2(s / 2, w / 2); PT(0, cy); PT(hl, 0); PT(hl, h / 4); PT(w - hl, h / 4); PT(w - hl, 0); PT(w, cy); PT(w - hl, h); PT(w - hl, 3 * h / 4); PT(hl, 3 * h / 4); PT(hl, h); break;
  case SHX_UDARROW: hl = MIN2(s / 2, h / 2); PT(cx, 0); PT(w, hl); PT(3 * w / 4, hl); PT(3 * w / 4, h - hl); PT(w, h - hl); PT(cx, h); PT(0, h - hl); PT(w / 4, h - hl); PT(w / 4, hl); PT(0, hl); break;
  case SHX_QUADARROW: case SHX_LRUARROW: {
    i32 sw = s * 225 / 1000 / 2, hh = s * 225 / 1000;
    int down = shape == SHX_QUADARROW;
    hl = s * 225 / 1000;
    if (!down) cy = h - hh;
    PT(cx, 0); PT(cx + hh, hl); PT(cx + sw, hl); PT(cx + sw, cy - sw); PT(w - hl, cy - sw); PT(w - hl, cy - hh); PT(w, cy); PT(w - hl, cy + hh); PT(w - hl, cy + sw);
    if (down) { PT(cx + sw, cy + sw); PT(cx + sw, h - hl); PT(cx + hh, h - hl); PT(cx, h); PT(cx - hh, h - hl); PT(cx - sw, h - hl); PT(cx - sw, cy + sw); }
    PT(hl, cy + sw); PT(hl, cy + hh); PT(0, cy); PT(hl, cy - hh); PT(hl, cy - sw); PT(cx - sw, cy - sw); PT(cx - sw, hl); PT(cx - hh, hl);
    break; }
  case SHX_BENTARROW: {
    i32 yc;
    t = s / 4; hw = s / 2; hl = s / 4; yc = hw / 2;
    PT(0, h); PT(0, yc - t / 2); PT(w - hl, yc - t / 2); PT(w - hl, 0); PT(w, yc); PT(w - hl, hw); PT(w - hl, yc + t / 2); PT(t, yc + t / 2); PT(t, h);
    break; }
  case SHX_UTURN: {
    i32 xr, yb;
    t = s / 4; hw = s / 2; hl = s / 4; xr = w - hw / 2; yb = h * 3 / 4 - hl;
    PT(0, h); PT(0, 0); PT(xr + t / 2, 0); PT(xr + t / 2, yb); PT(w, yb); PT(xr, yb + hl); PT(w - hw, yb); PT(xr - t / 2, yb); PT(xr - t / 2, t); PT(t, t); PT(t, h);
    break; }
  case SHX_LEFTUP: {
    i32 xc, yc;
    t = s / 4; hw = s / 2; hl = s / 4; xc = w - hw / 2; yc = h - hw / 2;
    PT(0, yc); PT(hl, yc - hw / 2); PT(hl, yc - t / 2); PT(xc - t / 2, yc - t / 2); PT(xc - t / 2, hl); PT(xc - hw / 2, hl); PT(xc, 0); PT(xc + hw / 2, hl);
    PT(xc + t / 2, hl); PT(xc + t / 2, yc + t / 2); PT(hl, yc + t / 2); PT(hl, yc + hw / 2);
    break; }
  case SHX_BENTUP: {
    i32 xc;
    t = s / 4; hw = s / 2; hl = s / 4; xc = w - hw / 2;
    PT(0, h - t); PT(xc - t / 2, h - t); PT(xc - t / 2, hl); PT(xc - hw / 2, hl); PT(xc, 0); PT(xc + hw / 2, hl); PT(xc + t / 2, hl); PT(xc + t / 2, h); PT(0, h);
    break; }
  case SHX_NOTCHED: hl = w - s / 2; PT(0, h / 4); PT(hl, h / 4); PT(hl, 0); PT(w, cy); PT(hl, h); PT(hl, 3 * h / 4); PT(0, 3 * h / 4); PT(s / 4, cy); break;
  case SHX_RARROWCALL: case SHX_LARROWCALL: {
    i32 bw = w * 65 / 100, k;
    t = s / 8; hw = s / 4; hl = s / 4;
    PT(0, 0); PT(bw, 0); PT(bw, cy - t); PT(w - hl, cy - t); PT(w - hl, cy - hw); PT(w, cy); PT(w - hl, cy + hw); PT(w - hl, cy + t); PT(bw, cy + t); PT(bw, h); PT(0, h);
    if (shape == SHX_LARROWCALL) for (k = 0; k < (i32)n; k++) xy[2 * k] = w - xy[2 * k];
    break; }
  case SHX_UARROWCALL: case SHX_DARROWCALL: {
    i32 bh = h * 65 / 100, k;
    t = s / 8; hw = s / 4; hl = s / 4;
    PT(0, h); PT(0, h - bh); PT(cx - t, h - bh); PT(cx - t, hl); PT(cx - hw, hl); PT(cx, 0); PT(cx + hw, hl); PT(cx + t, hl); PT(cx + t, h - bh); PT(w, h - bh); PT(w, h);
    if (shape == SHX_DARROWCALL) for (k = 0; k < (i32)n; k++) xy[2 * k + 1] = h - xy[2 * k + 1];
    break; }
  case SHX_LRARROWCALL: {
    i32 b0 = w * 26 / 100, b1 = w - b0;
    t = s / 8; hw = s / 4; hl = s / 4;
    PT(b0, 0); PT(b1, 0); PT(b1, cy - t); PT(w - hl, cy - t); PT(w - hl, cy - hw); PT(w, cy); PT(w - hl, cy + hw); PT(w - hl, cy + t); PT(b1, cy + t); PT(b1, h);
    PT(b0, h); PT(b0, cy + t); PT(hl, cy + t); PT(hl, cy + hw); PT(0, cy); PT(hl, cy - hw); PT(hl, cy - t); PT(b0, cy - t);
    break; }
  case SHX_FC_PROCESS: case SHX_FC_PREDEF: PT(0, 0); PT(w, 0); PT(w, h); PT(0, h); break;
  case SHX_FC_ALT: case SHX_ROUNDCALLOUT: {
    int wedge = shape == SHX_ROUNDCALLOUT;
    /* (parity 2026-12-30) a speech bubble's point where its adj1/adj2 put it (adj3: the corners) */
    if (wedge && (shape_adj(0, -999999) != -999999 || shape_adj(1, -999999) != -999999 || shape_adj(2, -999999) != -999999))
      return shape_wedgebox(xy, max, w, h, (i32)((long long)s * shape_adj(2, 16667) / 100000),
                            cx + (i32)((long long)w * shape_adj(0, -20833) / 100000), cy + (i32)((long long)h * shape_adj(1, 62500) / 100000));
    n = arc(xy, n, max, w - r, r, r, r, 2700, 3600, 6); n = arc(xy, n, max, w - r, h - r, r, r, 0, 900, 6);
    if (wedge) { PT(w / 3, h); PT(w * 292 / 1000, h + h / 8); PT(w / 6, h); }
    n = arc(xy, n, max, r, h - r, r, r, 900, 1800, 6); n = arc(xy, n, max, r, r, r, r, 1800, 2700, 6);
    break; }
  case SHX_FC_DECISION: case SHX_FC_SORT: PT(cx, 0); PT(w, cy); PT(cx, h); PT(0, cy); break;
  case SHX_FC_DATA: PT(w / 5, 0); PT(w, 0); PT(w - w / 5, h); PT(0, h); break;
  case SHX_FC_DOCUMENT: PT(0, 0); PT(w, 0); PT(w, h * 80 / 100); n = wavy(xy, n, max, w, 0, h * 86 / 100, -h * 9 / 100, 2); break;
  case SHX_FC_MULTIDOC:
    PT(0, h * 14 / 100); PT(w * 7 / 100, h * 14 / 100); PT(w * 7 / 100, h * 7 / 100); PT(w * 14 / 100, h * 7 / 100); PT(w * 14 / 100, 0); PT(w, 0);
    PT(w, h * 72 / 100); PT(w * 93 / 100, h * 72 / 100); PT(w * 93 / 100, h * 79 / 100); PT(w * 86 / 100, h * 79 / 100);
    n = wavy(xy, n, max, w * 86 / 100, 0, h * 87 / 100, -h * 8 / 100, 2);
    break;
  case SHX_FC_TERMINATOR: {
    i32 e = MIN2(cy, cx);
    n = arc(xy, n, max, w - e, cy, e, cy, 2700, 4500, 16); n = arc(xy, n, max, e, cy, e, cy, 900, 2700, 16);
    break; }
  case SHX_FC_PREP: PT(w / 5, 0); PT(w - w / 5, 0); PT(w, cy); PT(w - w / 5, h); PT(w / 5, h); PT(0, cy); break;
  case SHX_FC_MANUALIN: PT(0, h / 5); PT(w, 0); PT(w, h); PT(0, h); break;
  case SHX_FC_MANUALOP: PT(0, 0); PT(w, 0); PT(w - w / 5, h); PT(w / 5, h); break;
  case SHX_FC_CONNECTOR: return arc(xy, 0, max, cx, cy, cx, cy, 0, 3600, 48) - 1;
  case SHX_FC_OFFPAGE: PT(0, 0); PT(w, 0); PT(w, h * 8 / 10); PT(cx, h); PT(0, h * 8 / 10); break;
  case SHX_FC_CARD: PT(w / 5, 0); PT(w, 0); PT(w, h); PT(0, h); PT(0, h / 5); break;
  case SHX_FC_COLLATE: PT(0, 0); PT(w, 0); PT(cx, cy); PT(w, h); PT(0, h); PT(cx, cy); break;
  case SHX_FC_EXTRACT: PT(cx, 0); PT(w, h); PT(0, h); break;
  case SHX_FC_MERGE: PT(0, 0); PT(w, 0); PT(cx, h); break;
  case SHX_FC_DELAY: PT(0, 0); n = arc(xy, n, max, cx, cy, cx, cy, 2700, 4500, 24); PT(0, h); break;
  case SHX_FC_DISPLAY: PT(0, cy); PT(w / 6, 0); n = arc(xy, n, max, w * 5 / 6, cy, w / 6, cy, 2700, 4500, 16); PT(w / 6, h); break;
  case SHX_FC_STORAGE: n = arc(xy, n, max, w / 6, cy, w / 6, cy, 900, 2700, 16); n = arc(xy, n, max, w, cy, w / 6, cy, 2700, 900, 16); break;
  case SHX_OVALCALLOUT: {
    int i;
    if (shape_adj(0, -999999) != -999999 || shape_adj(1, -999999) != -999999) {
      /* (parity 2026-12-30) the point where adj1/adj2 put it, the wedge's base a tenth of the way round either side of its direction */
      i32 tx = cx + (i32)((long long)w * shape_adj(0, -20833) / 100000), ty = cy + (i32)((long long)h * shape_adj(1, 62500) / 100000);
      int at = iatan2((i32)((long long)(ty - cy) * (w ? w : 1) / (h ? h : 1)), tx - cx), done = 0;
      for (i = 0; i < 64; i++) {
        int a = i * 3600 / 64, d = (a - at + 5400) % 3600 - 1800;
        if (d > -170 && d < 170) { if (!done) { PT(tx, ty); done = 1; } continue; }
        PT(cx + (long)cx * icos(a) / TRIG_ONE, cy + (long)cy * isin(a) / TRIG_ONE);
      }
      break;
    }
    for (i = 0; i < 64; i++) {
      int a = i * 3600 / 64;
      if (a > 950 && a < 1250) continue;
      PT(cx + (long)cx * icos(a) / TRIG_ONE, cy + (long)cy * isin(a) / TRIG_ONE);
      if (a <= 950 && (i + 1) * 3600 / 64 > 950) PT(w * 292 / 1000, h + h / 8);
    }
    break; }
  case SHX_STAR6: return star(xy, max, w, h, 6, 577);
  case SHX_STAR7: return star(xy, max, w, h, 7, 692);
  case SHX_STAR8: return star(xy, max, w, h, 8, 765);
  case SHX_STAR10: return star(xy, max, w, h, 10, 851);
  case SHX_STAR12: return star(xy, max, w, h, 12, 750);
  case SHX_STAR16: return star(xy, max, w, h, 16, 750);
  case SHX_STAR24: return star(xy, max, w, h, 24, 750);
  case SHX_STAR32: return star(xy, max, w, h, 32, 800);
  case SHX_SEAL1: return table(xy, max, w, h, seal1, 24);
  case SHX_SEAL2: return table(xy, max, w, h, seal2, 28);
  case SHX_ICON: PT(0, 0); PT(w, 0); PT(w, h); PT(0, h); break;
  /* (parity 2026-12-30) the presets with lines inside (shapex_inner draws those) and open ones */
  case SHX_CUBE: case SHX_BEVEL: case SHX_FC_INTERNAL: case SHX_FRAME:
    if (shape == SHX_CUBE) { t = (i32)((long long)s * shape_adj(0, 25000) / 100000); PT(0, t); PT(t, 0); PT(w, 0); PT(w, h - t); PT(w - t, h); PT(0, h); }
    else { PT(0, 0); PT(w, 0); PT(w, h); PT(0, h); }
    break;
  case SHX_CAN: case SHX_FC_DISK:
    t = shape == SHX_CAN ? (i32)((long long)s * shape_adj(0, 25000) / 200000) : h / 6;
    n = arc(xy, n, max, cx, t, cx, t, 1800, 3600, 16); n = arc(xy, n, max, cx, h - t, cx, t, 0, 1800, 16);
    break;
  case SHX_FC_DRUM:
    t = w / 6;
    n = arc(xy, n, max, t, cy, t, cy, 900, 2700, 16); n = arc(xy, n, max, w - t, cy, t, cy, 2700, 4500, 16);
    break;
  case SHX_SMILEY: case SHX_FC_OR: case SHX_FC_SUMMING:
    return arc(xy, 0, max, cx, cy, cx, cy, 0, 3600, 48) - 1;
  case SHX_DONUT: {
    /* a ring: round the outside, then the hole the other way round (so it isn't filled) */
    i32 d = (i32)((long long)s * shape_adj(0, 25000) / 100000);
    n = arc(xy, n, max, cx, cy, cx, cy, 0, 3600, 48);
    n = arc(xy, n, max, cx, cy, cx - d, cy - d, 3600, 0, 48);
    break; }
  case SHX_BLOCKARC: {
    /* a band round from adj1 to adj2 (60000ths of a degree), adj3 its thickness */
    int a0 = (int)(shape_adj(0, 10800000) / 6000), a1 = (int)(shape_adj(1, 0) / 6000);
    i32 d = (i32)((long long)s * shape_adj(2, 25000) / 100000);
    if (a1 <= a0) a1 += 3600;
    n = arc(xy, n, max, cx, cy, cx, cy, a0, a1, 32);
    n = arc(xy, n, max, cx, cy, cx - d, cy - d, a1, a0, 32);
    break; }
  case SHX_ARC: {
    int a0 = (int)(shape_adj(0, 16200000) / 6000), a1 = (int)(shape_adj(1, 0) / 6000);
    if (a1 <= a0) a1 += 3600;
    *closed = 0;
    return arc(xy, 0, max, cx, cy, cx, cy, a0, a1, 32);
  }
  case SHX_LBRACKET: case SHX_RBRACKET: {
    i32 r2 = (i32)((long long)s * shape_adj(0, 8333) / 100000);
    *closed = 0;
    if (shape == SHX_LBRACKET) { n = arc(xy, n, max, w, r2, w, r2, 2700, 1800, 8); n = arc(xy, n, max, w, h - r2, w, r2, 1800, 900, 8); }
    else { n = arc(xy, n, max, 0, r2, w, r2, 2700, 3600, 8); n = arc(xy, n, max, 0, h - r2, w, r2, 0, 900, 8); }
    break; }
  case SHX_LBRACE: case SHX_RBRACE: {
    i32 r2 = (i32)((long long)s * shape_adj(0, 8333) / 100000), my = (i32)((long long)h * shape_adj(1, 50000) / 100000), hw = w / 2;
    *closed = 0;
    if (shape == SHX_LBRACE) {
      n = arc(xy, n, max, w, r2, hw, r2, 2700, 1800, 6); n = arc(xy, n, max, 0, my - r2, hw, r2, 0, 900, 6);
      n = arc(xy, n, max, 0, my + r2, hw, r2, 2700, 3600, 6); n = arc(xy, n, max, w, h - r2, hw, r2, 1800, 900, 6);
    } else {
      n = arc(xy, n, max, 0, r2, hw, r2, 2700, 3600, 6); n = arc(xy, n, max, w, my - r2, hw, r2, 1800, 900, 6);
      n = arc(xy, n, max, w, my + r2, hw, r2, 2700, 1800, 6); n = arc(xy, n, max, 0, h - r2, hw, r2, 0, 900, 6);
    }
    break; }
  /* (parity 2026-12-30) more of Word's presets */
  case SHX_MPLUS: case SHX_MMINUS: case SHX_MDIV: {
    i32 dx = (i32)((long)w * 73490 / 200000), dy = (i32)((long)h * 73490 / 200000);
    t = (i32)((long long)(shape == SHX_MPLUS ? s : h) * shape_adj(0, 23520) / 200000);
    if (shape != SHX_MPLUS) { PT(cx - dx, cy - t); PT(cx + dx, cy - t); PT(cx + dx, cy + t); PT(cx - dx, cy + t); break; }
    PT(cx - t, cy - dy); PT(cx + t, cy - dy); PT(cx + t, cy - t); PT(cx + dx, cy - t); PT(cx + dx, cy + t); PT(cx + t, cy + t);
    PT(cx + t, cy + dy); PT(cx - t, cy + dy); PT(cx - t, cy + t); PT(cx - dx, cy + t); PT(cx - dx, cy - t); PT(cx - t, cy - t);
    break; }
  case SHX_MMULT: {
    /* arms along the box's diagonals, adj thick (of the shorter side), to 0.9 of the way to the corners */
    long len = isqrt_l((long long)w * w + (long long)h * h), ux = len ? (long)w * 1000 / len : 707, uy = len ? (long)h * 1000 / len : 707;
    long R = len * 19 / 50, th = (long)((long long)s * shape_adj(0, 23520) / 200000), in = len ? th * len / (w > h ? w : h) : th;
    int k;
    static const int sx[4] = { 1, 1, -1, -1 }, sy[4] = { -1, 1, 1, -1 };
    for (k = 0; k < 4; k++) {
      long ax = sx[k] * ux, ay = sy[k] * uy, px = -ay, py = ax;            /* the arm's direction and its clockwise side */
      long bx = sx[k] * ux + sx[(k + 1) & 3] * ux, by = sy[k] * uy + sy[(k + 1) & 3] * uy, bl = labs(bx) + labs(by);
      PT(cx + (ax * R - px * th) / 1000, cy + (ay * R - py * th) / 1000);
      PT(cx + (ax * R + px * th) / 1000, cy + (ay * R + py * th) / 1000);
      if (bl) PT(cx + bx * in / bl, cy + by * in / bl);
    }
    break; }
  case SHX_SNIP2SAME: {
    i32 d1 = (i32)((long long)s * shape_adj(0, 16667) / 100000), d2 = (i32)((long long)s * shape_adj(1, 0) / 100000);
    PT(d1, 0); PT(w - d1, 0); PT(w, d1); PT(w, h - d2); PT(w - d2, h); PT(d2, h); PT(0, h - d2); PT(0, d1);
    break; }
  case SHX_SNIPROUND: {
    i32 d1 = (i32)((long long)s * shape_adj(0, 16667) / 100000), d2 = (i32)((long long)s * shape_adj(1, 16667) / 100000);
    n = arc(xy, n, max, d1, d1, d1, d1, 1800, 2700, 6); PT(w - d2, 0); PT(w, d2); PT(w, h); PT(0, h);
    break; }
  case SHX_ROUND1: t = (i32)((long long)s * shape_adj(0, 16667) / 100000); PT(0, 0); n = arc(xy, n, max, w - t, t, t, t, 2700, 3600, 6); PT(w, h); PT(0, h); break;
  case SHX_NONISO: {
    i32 a1 = (i32)((long long)s * shape_adj(0, 25000) / 100000), a2 = (i32)((long long)s * shape_adj(1, 25000) / 100000);
    PT(a1, 0); PT(w - a2, 0); PT(w, h); PT(0, h);
    break; }
  case SHX_PIEWEDGE: n = arc(xy, n, max, w, h, w, h, 1800, 2700, 16); PT(w, h); break;
  case SHX_FC_OFFLINE: PT(0, 0); PT(w, 0); PT(cx, h); break;
  case SHX_FC_MTAPE: {
    long k7 = 7071;
    n = arc(xy, n, max, cx, cy, cx, cy, 900, 4050, 40);
    PT(w, cy + (i32)((long)cy * k7 / 10000)); PT(w, h);
    break; }
  case SHX_LINEINV: *closed = 0; PT(0, h); PT(w, 0); break;
  case SHX_CHARTX: case SHX_CHARTPLUS: case SHX_CHARTSTAR:
  case SHX_AB_BLANK: case SHX_AB_HOME: case SHX_AB_HELP: case SHX_AB_INFO: case SHX_AB_FORWARD: case SHX_AB_BACK: case SHX_AB_BEGIN:
  case SHX_AB_END: case SHX_AB_RETURN: case SHX_AB_DOC: case SHX_AB_SOUND: case SHX_AB_MOVIE:
  case SHX_CALL1: case SHX_CALL2: case SHX_CALL3: case SHX_BCALL1: case SHX_BCALL2: case SHX_BCALL3:
  case SHX_ACALL1: case SHX_ACALL2: case SHX_ACALL3: case SHX_ABCALL1: case SHX_ABCALL2: case SHX_ABCALL3:
    PT(0, 0); PT(w, 0); PT(w, h); PT(0, h);         /* (their lines inside come from shapex_inner) */
    break;
  case SHX_GEAR6: case SHX_GEAR9: {
    /* teeth round the rim: each a quarter of its share of the circle wide at the top */
    int m = shape == SHX_GEAR6 ? 6 : 9, k, q = 3600 / (m * 4);
    long in = 1000 - (long)shape_adj(0, shape == SHX_GEAR6 ? 15000 : 10000) / 100 * 2;
    for (k = 0; k < m; k++) {
      int a = 2700 + k * 3600 / m;
      PT(cx + (long)cx * in / 1000 * icos(a - q * 3 / 2) / TRIG_ONE, cy + (long)cy * in / 1000 * isin(a - q * 3 / 2) / TRIG_ONE);
      PT(cx + (long)cx * icos(a - q / 2) / TRIG_ONE, cy + (long)cy * isin(a - q / 2) / TRIG_ONE);
      PT(cx + (long)cx * icos(a + q / 2) / TRIG_ONE, cy + (long)cy * isin(a + q / 2) / TRIG_ONE);
      PT(cx + (long)cx * in / 1000 * icos(a + q * 3 / 2) / TRIG_ONE, cy + (long)cy * in / 1000 * isin(a + q * 3 / 2) / TRIG_ONE);
    }
    break; }
  case SHX_STRIPED: {
    i32 x0 = s * 5 / 32, hx = w - (i32)((long long)s * shape_adj(1, 50000) / 100000), th = (i32)((long long)h * shape_adj(0, 50000) / 200000);
    PT(x0, cy - th); PT(hx, cy - th); PT(hx, 0); PT(w, cy); PT(hx, h); PT(hx, cy + th); PT(x0, cy + th);
    break; }
  case SHX_UDARROWCALL: case SHX_QUADARROWCALL: {
    int quad = shape == SHX_QUADARROWCALL;
    long d = quad ? 18515 : 25000;
    i32 th = (i32)((long long)s * shape_adj(0, d) / 200000), aw = (i32)((long long)s * shape_adj(1, d) / 100000), al = (i32)((long long)s * shape_adj(2, d) / 100000);
    i32 by = (i32)((long long)h * shape_adj(3, 48123) / 200000), bx = quad ? (i32)((long long)w * shape_adj(3, 48123) / 200000) : cx;
    PT(cx, 0); PT(cx + aw, al); PT(cx + th, al); PT(cx + th, cy - by); PT(cx + bx, cy - by);
    if (quad) { PT(cx + bx, cy - th); PT(w - al, cy - th); PT(w - al, cy - aw); PT(w, cy); PT(w - al, cy + aw); PT(w - al, cy + th); PT(cx + bx, cy + th); }
    PT(cx + bx, cy + by); PT(cx + th, cy + by); PT(cx + th, h - al); PT(cx + aw, h - al); PT(cx, h); PT(cx - aw, h - al); PT(cx - th, h - al);
    PT(cx - th, cy + by); PT(cx - bx, cy + by);
    if (quad) { PT(cx - bx, cy + th); PT(al, cy + th); PT(al, cy + aw); PT(0, cy); PT(al, cy - aw); PT(al, cy - th); PT(cx - bx, cy - th); }
    PT(cx - bx, cy - by); PT(cx - th, cy - by); PT(cx - th, al); PT(cx - aw, al);
    break; }
  /* (parity 2026-12-30) curved arrows: a band round the left side, its head at the bottom pointing right
     (adj1 the band, adj2 the head's width, adj3 its length); the others turned and mirrored from it */
  case SHX_CURVEDR: case SHX_CURVEDL: case SHX_CURVEDU: case SHX_CURVEDD: {
    int tr = shape == SHX_CURVEDU || shape == SHX_CURVEDD, k;
    i32 bw = tr ? h : w, bh = tr ? w : h, bs = MIN2(bw, bh);
    i32 th = (i32)((long long)bs * shape_adj(0, 25000) / 100000), aw = (i32)((long long)bs * shape_adj(1, 50000) / 100000);
    i32 al = (i32)((long long)bs * shape_adj(2, 25000) / 100000), ex = bw - al, ry = (bh - aw / 2 + th / 2) / 2;
    if (th > aw) th = aw;
    PT(ex, th); PT(ex, 0);
    n = arc(xy, n, max, ex, ry, ex, ry, 2700, 900, 24);
    PT(ex, bh); PT(bw, bh - aw / 2); PT(ex, bh - aw); PT(ex, bh - aw / 2 - th / 2);
    n = arc(xy, n, max, ex, ry, ex - th, ry - th, 900, 2700, 24);
    for (k = 0; k < (int)n; k++) {
      i32 x = xy[2 * k], y = xy[2 * k + 1];
      if (tr) { xy[2 * k] = y; xy[2 * k + 1] = x; }                /* (down: turned over the diagonal) */
      if (shape == SHX_CURVEDL) xy[2 * k] = w - xy[2 * k];
      if (shape == SHX_CURVEDU) xy[2 * k + 1] = h - xy[2 * k + 1];
    }
    break; }
  case SHX_CIRCARROW: case SHX_LCIRCARROW: case SHX_LRCIRCARROW: {
    /* a band round from the left over the top (adj1 its thickness, adj2 the heads' width), a head at its end (both ends) */
    i32 th = (i32)((long long)s * shape_adj(0, 12500) / 100000), aw = (i32)((long long)s * shape_adj(1, 25000) / 100000), d = (aw - th) / 2, k;
    i32 rx = cx - (d > 0 ? d : 0), ry = cy - (d > 0 ? d : 0);
    int a0 = 1800, a1 = 3400, both = shape == SHX_LRCIRCARROW, tip = 160;
    if (d < 0) d = 0;
    if (both) { PT(cx + (long)(rx - th / 2) * icos(a0 - tip) / TRIG_ONE, cy + (long)(ry - th / 2) * isin(a0 - tip) / TRIG_ONE);
                PT(cx + (long)(rx + d) * icos(a0) / TRIG_ONE, cy + (long)(ry + d) * isin(a0) / TRIG_ONE); }
    n = arc(xy, n, max, cx, cy, rx, ry, a0, a1, 28);
    PT(cx + (long)(rx + d) * icos(a1) / TRIG_ONE, cy + (long)(ry + d) * isin(a1) / TRIG_ONE);
    PT(cx + (long)(rx - th / 2) * icos(a1 + tip) / TRIG_ONE, cy + (long)(ry - th / 2) * isin(a1 + tip) / TRIG_ONE);
    PT(cx + (long)(rx - th - d) * icos(a1) / TRIG_ONE, cy + (long)(ry - th - d) * isin(a1) / TRIG_ONE);
    n = arc(xy, n, max, cx, cy, rx - th, ry - th, a1, a0, 28);
    if (both) PT(cx + (long)(rx - th - d) * icos(a0) / TRIG_ONE, cy + (long)(ry - th - d) * isin(a0) / TRIG_ONE);
    if (shape == SHX_LCIRCARROW) for (k = 0; k < (i32)n; k++) xy[2 * k] = w - xy[2 * k];
    break; }
  case SHX_SWOOSH: {
    /* from a point at the bottom left, sweeping up to a head at the top right */
    int i;
    for (i = 0; i <= 12; i++) {                                         /* the lower edge: a quadratic curve */
      long u = 12 - i, v = i;
      PT((2 * u * v * (w * 45 / 100) + v * v * (w * 80 / 100)) / 144, (u * u * h + 2 * u * v * (h * 78 / 100) + v * v * (h * 36 / 100)) / 144);
    }
    PT(w * 84 / 100, h * 46 / 100); PT(w, h / 6); PT(w * 76 / 100, 0); PT(w * 75 / 100, h * 20 / 100);
    for (i = 1; i < 12; i++) {                                          /* the upper edge, back */
      long u = 12 - i, v = i;
      PT((u * u * (w * 75 / 100) + 2 * u * v * (w * 40 / 100)) / 144, (u * u * (h * 20 / 100) + 2 * u * v * (h * 58 / 100) + v * v * h) / 144);
    }
    break; }
  case SHX_SUN: return star(xy, max, w, h, 8, 560);                    /* (the disc inside: shapex_inner) */
  case SHX_BRACKETPAIR: case SHX_BRACEPAIR: {
    /* the left one here, the right one among the lines inside */
    i32 r2 = (i32)((long long)s * shape_adj(0, shape == SHX_BRACKETPAIR ? 16667 : 8333) / 100000);
    *closed = 0;
    if (shape == SHX_BRACKETPAIR) { n = arc(xy, n, max, r2, r2, r2, r2, 2700, 1800, 8); n = arc(xy, n, max, r2, h - r2, r2, r2, 1800, 900, 8); }
    else {
      n = arc(xy, n, max, 2 * r2, r2, r2, r2, 2700, 1800, 6); n = arc(xy, n, max, 0, cy - r2, r2, r2, 0, 900, 6);
      n = arc(xy, n, max, 0, cy + r2, r2, r2, 2700, 3600, 6); n = arc(xy, n, max, 2 * r2, h - r2, r2, r2, 1800, 900, 6);
    }
    break; }
  case SHX_RIBBON: case SHX_RIBBON2: case SHX_ERIBBON: case SHX_ERIBBON2: {
    /* the middle (adj2 of the width) in front, the ends behind it with a notch; tilted up: upside down;
       curved: every point lifted along a curve (its middle h/8 lower) */
    i32 m0 = (i32)((long long)w * (100000 - shape_adj(1, 50000)) / 200000), m1 = w - m0, e = h * 5 / 6, f = h / 6, k;
    int curved = shape == SHX_ERIBBON || shape == SHX_ERIBBON2, up = shape == SHX_RIBBON2 || shape == SHX_ERIBBON2, i;
    i32 px[14] = { 0, m0, m0, m1, m1, w, w - w / 8, w, m1, m1, m0, m0, 0, w / 8 }, py[14] = { 0, 0, f, f, 0, 0, e / 2, e, e, h, h, e, e, e / 2 };
    for (i = 0; i < 14; i++) {
      /* (the long edges in pieces, so the curve shows on them) */
      int j, steps = curved && (i == 2 || i == 9) ? 8 : 1;
      for (j = 0; j < steps; j++) PT(px[i] + (px[(i + 1) % 14] - px[i]) * j / steps, py[i] + (py[(i + 1) % 14] - py[i]) * j / steps);
    }
    for (k = 0; k < (i32)n; k++) {
      if (curved) { long u = 2L * xy[2 * k] - w; xy[2 * k + 1] = (i32)(xy[2 * k + 1] * 7L / 8 + (long)h / 8 - (long)h / 8 * u / (w ? w : 1) * u / (w ? w : 1)); }
      if (up) xy[2 * k + 1] = h - xy[2 * k + 1];
    }
    break; }
  case SHX_LRRIBBON:
    PT(0, h * 35 / 100); PT(w / 6, 0); PT(w / 6, h * 15 / 100); PT(cx, h * 15 / 100); PT(cx, h * 45 / 100); PT(w * 5 / 6, h * 45 / 100);
    PT(w * 5 / 6, h * 30 / 100); PT(w, h * 65 / 100); PT(w * 5 / 6, h); PT(w * 5 / 6, h * 85 / 100); PT(cx, h * 85 / 100); PT(cx, h * 55 / 100);
    PT(w / 6, h * 55 / 100); PT(w / 6, h * 70 / 100);
    break;
  case SHX_VSCROLL: case SHX_HSCROLL: {
    /* the paper, rolled at the top to the right and at the bottom to the left (horizontal: turned) */
    int tr = shape == SHX_HSCROLL, k;
    i32 bw = tr ? h : w, bh = tr ? w : h, q = (i32)((long long)MIN2(bw, bh) * shape_adj(0, 12500) / 200000);
    PT(q, 0); PT(bw - q, 0); n = arc(xy, n, max, bw - q, q, q, q, 2700, 4500, 8); PT(bw - q, bh); PT(q, bh);
    n = arc(xy, n, max, q, bh - q, q, q, 900, 2700, 8);
    if (tr) for (k = 0; k < (int)n; k++) { i32 x = xy[2 * k]; xy[2 * k] = xy[2 * k + 1]; xy[2 * k + 1] = x; }
    break; }
  case SHX_FUNNEL: {
    i32 eh = h / 8, nb = w / 12;
    n = arc(xy, n, max, cx, eh, cx, eh, 1800, 3600, 24);
    PT(cx + nb, h - nb); n = arc(xy, n, max, cx, h - nb, nb, nb, 0, 1800, 6); PT(cx - nb, h - nb);
    break; }
  default: return 0;
  }
  return n;
}
#undef PT
/* see objfx.h */
#define SEG(A, B, C, D) do { if (n < max) { seg[4 * n] = (i32)(A); seg[4 * n + 1] = (i32)(B); seg[4 * n + 2] = (i32)(C); seg[4 * n + 3] = (i32)(D); n++; } } while (0)
static u32 arcseg(i32 *seg, u32 n, u32 max, long cx, long cy, long rx, long ry, int a0, int a1, int steps)
{
  int i;
  for (i = 0; i < steps; i++) {
    int a = a0 + (int)((long)(a1 - a0) * i / steps), b = a0 + (int)((long)(a1 - a0) * (i + 1) / steps);
    SEG(cx + rx * icos(a) / TRIG_ONE, cy + ry * isin(a) / TRIG_ONE, cx + rx * icos(b) / TRIG_ONE, cy + ry * isin(b) / TRIG_ONE);
  }
  return n;
}
u32 shapex_inner(int shape, i32 w, i32 h, i32 *seg, u32 max)
{
  u32 n = 0;
  i32 s = MIN2(w, h), cx = w / 2, cy = h / 2, t;
  switch (shape) {
  case SHX_CUBE:
    t = (i32)((long long)s * shape_adj(0, 25000) / 100000);
    SEG(0, t, w - t, t); SEG(w - t, t, w, 0); SEG(w - t, t, w - t, h);
    break;
  case SHX_BEVEL:
    t = (i32)((long long)s * shape_adj(0, 12500) / 100000);
    SEG(t, t, w - t, t); SEG(w - t, t, w - t, h - t); SEG(w - t, h - t, t, h - t); SEG(t, h - t, t, t);
    SEG(0, 0, t, t); SEG(w, 0, w - t, t); SEG(w, h, w - t, h - t); SEG(0, h, t, h - t);
    break;
  case SHX_FRAME:
    t = (i32)((long long)s * shape_adj(0, 12500) / 100000);
    SEG(t, t, w - t, t); SEG(w - t, t, w - t, h - t); SEG(w - t, h - t, t, h - t); SEG(t, h - t, t, t);
    break;
  case SHX_FC_INTERNAL: SEG(w / 8, 0, w / 8, h); SEG(0, h / 8, w, h / 8); break;
  case SHX_CAN: case SHX_FC_DISK:
    t = shape == SHX_CAN ? (i32)((long long)s * shape_adj(0, 25000) / 200000) : h / 6;
    n = arcseg(seg, n, max, cx, t, cx, t, 0, 1800, 16);         /* the top's front rim */
    break;
  case SHX_FC_DRUM: n = arcseg(seg, n, max, w - w / 6, cy, w / 6, cy, 900, 2700, 16); break;
  case SHX_FC_OR: SEG(cx, 0, cx, h); SEG(0, cy, w, cy); break;
  case SHX_FC_SUMMING: {
    i32 dx = (i32)((long)cx * 7071 / 10000), dy = (i32)((long)cy * 7071 / 10000);
    SEG(cx - dx, cy - dy, cx + dx, cy + dy); SEG(cx + dx, cy - dy, cx - dx, cy + dy);
    break; }
  case SHX_SMILEY: {
    /* two eyes and the smile (adj: how much it smiles, 4653 by default) */
    long sm = shape_adj(0, 4653);
    i32 er = s / 20, my = h * 3 / 4 - (i32)((long long)h * sm / 100000);
    n = arcseg(seg, n, max, w * 35 / 100, h * 38 / 100, er, er * h / (w ? w : 1), 0, 3600, 8);
    n = arcseg(seg, n, max, w * 65 / 100, h * 38 / 100, er, er * h / (w ? w : 1), 0, 3600, 8);
    {
      int i;
      i32 x0 = w * 30 / 100, x1 = w * 70 / 100, d = (i32)((long long)h * sm / 100000) * 2;
      for (i = 0; i < 8; i++) {
        /* a parabola through the corners of the mouth, dipping d at its middle */
        long u0 = 2 * i - 8, u1 = 2 * i - 6;
        SEG(x0 + (x1 - x0) * i / 8, my + d - d * u0 * u0 / 64, x0 + (x1 - x0) * (i + 1) / 8, my + d - d * u1 * u1 / 64);
      }
    }
    break; }
  case SHX_MDIV: {
    i32 th = (i32)((long long)h * shape_adj(0, 23520) / 200000), gap = (i32)((long long)h * shape_adj(1, 5880) / 100000), r = (i32)((long long)h * shape_adj(2, 11760) / 200000);
    n = arcseg(seg, n, max, cx, cy - th - gap - r, r, r, 0, 3600, 12);
    n = arcseg(seg, n, max, cx, cy + th + gap + r, r, r, 0, 3600, 12);
    break; }
  case SHX_FC_OFFLINE: SEG(cx - w / 10, h * 4 / 5, cx + w / 10, h * 4 / 5); break;
  case SHX_CHARTX: SEG(0, 0, w, h); SEG(w, 0, 0, h); break;
  case SHX_CHARTPLUS: SEG(cx, 0, cx, h); SEG(0, cy, w, cy); break;
  case SHX_CHARTSTAR: SEG(0, 0, w, h); SEG(w, 0, 0, h); SEG(cx, 0, cx, h); break;
  case SHX_AB_BLANK: case SHX_AB_HOME: case SHX_AB_HELP: case SHX_AB_INFO: case SHX_AB_FORWARD: case SHX_AB_BACK: case SHX_AB_BEGIN:
  case SHX_AB_END: case SHX_AB_RETURN: case SHX_AB_DOC: case SHX_AB_SOUND: case SHX_AB_MOVIE: {
    /* the button's bevel, then its picture in the middle three quarters (of the shorter side) */
    i32 b = s / 16, g = s * 3 / 8, x0 = cx - g, x1 = cx + g, y0 = cy - g, y1 = cy + g;
    SEG(b, b, w - b, b); SEG(w - b, b, w - b, h - b); SEG(w - b, h - b, b, h - b); SEG(b, h - b, b, b);
    SEG(0, 0, b, b); SEG(w, 0, w - b, b); SEG(w, h, w - b, h - b); SEG(0, h, b, h - b);
    switch (shape) {
    case SHX_AB_FORWARD: case SHX_AB_END: SEG(x0, y0, x1, cy); SEG(x1, cy, x0, y1); SEG(x0, y1, x0, y0); if (shape == SHX_AB_END) SEG(x1, y0, x1, y1); break;
    case SHX_AB_BACK: case SHX_AB_BEGIN: SEG(x1, y0, x0, cy); SEG(x0, cy, x1, y1); SEG(x1, y1, x1, y0); if (shape == SHX_AB_BEGIN) SEG(x0, y0, x0, y1); break;
    case SHX_AB_HOME: SEG(x0, cy, cx, y0); SEG(cx, y0, x1, cy); SEG(x0 + g / 4, cy, x0 + g / 4, y1); SEG(x0 + g / 4, y1, x1 - g / 4, y1); SEG(x1 - g / 4, y1, x1 - g / 4, cy); break;
    case SHX_AB_DOC: SEG(x0 + g / 3, y0, x1 - g / 2, y0); SEG(x1 - g / 2, y0, x1 - g / 3, y0 + g / 3); SEG(x1 - g / 3, y0 + g / 3, x1 - g / 3, y1); SEG(x1 - g / 3, y1, x0 + g / 3, y1); SEG(x0 + g / 3, y1, x0 + g / 3, y0); break;
    case SHX_AB_HELP: n = arcseg(seg, n, max, cx, y0 + g / 2, g / 2, g / 2, 1800, 4500, 8); SEG(cx, cy, cx, y1 - g / 3); SEG(cx, y1 - g / 6, cx, y1); break;
    case SHX_AB_INFO: n = arcseg(seg, n, max, cx, cy, g, g, 0, 3600, 16); SEG(cx, y0 + g / 2, cx, y0 + g * 2 / 3); SEG(cx, cy - g / 6, cx, y1 - g / 3); break;
    case SHX_AB_RETURN: SEG(x1, y0, x1, cy); n = arcseg(seg, n, max, cx, cy, g, g, 0, 1800, 8); SEG(x0, cy, x0, y0); SEG(x0 - g / 4, y0 + g / 3, x0, y0); SEG(x0, y0, x0 + g / 4, y0 + g / 3); break;
    case SHX_AB_SOUND: SEG(x0, cy - g / 3, x0 + g / 2, cy - g / 3); SEG(x0 + g / 2, cy - g / 3, cx + g / 4, y0); SEG(cx + g / 4, y0, cx + g / 4, y1); SEG(cx + g / 4, y1, x0 + g / 2, cy + g / 3); SEG(x0 + g / 2, cy + g / 3, x0, cy + g / 3); SEG(x0, cy + g / 3, x0, cy - g / 3); break;
    case SHX_AB_MOVIE: SEG(x0, y0 + g / 2, cx + g / 3, y0 + g / 2); SEG(cx + g / 3, y0 + g / 2, cx + g / 3, y1 - g / 2); SEG(cx + g / 3, y1 - g / 2, x0, y1 - g / 2); SEG(x0, y1 - g / 2, x0, y0 + g / 2); SEG(cx + g / 3, cy, x1, y0 + g / 2); SEG(x1, y0 + g / 2, x1, y1 - g / 2); SEG(x1, y1 - g / 2, cx + g / 3, cy); break;
    default: break;
    }
    break; }
  case SHX_CALL1: case SHX_CALL2: case SHX_CALL3: case SHX_BCALL1: case SHX_BCALL2: case SHX_BCALL3:
  case SHX_ACALL1: case SHX_ACALL2: case SHX_ACALL3: case SHX_ABCALL1: case SHX_ABCALL2: case SHX_ABCALL3: {
    /* the leader from the box out to where its adjustments say (Word's defaults), an accent bar beside the box */
    static const long d1[4] = { 18750, -8333, 112500, -38333 }, d2[6] = { 18750, -8333, 18750, -16667, 112500, -46667 },
                      d3[8] = { 18750, -8333, 18750, -16667, 100000, -16667, 112963, -8333 };
    int kind = (shape - SHX_CALL1) % 3, accent = shape >= SHX_ACALL1, pts = kind + 2, k;
    const long *d = kind == 0 ? d1 : kind == 1 ? d2 : d3;
    i32 px[4], py[4];
    for (k = 0; k < pts; k++) {
      py[k] = (i32)((long long)h * shape_adj(2 * k, d[2 * k]) / 100000);
      px[k] = (i32)((long long)w * shape_adj(2 * k + 1, d[2 * k + 1]) / 100000);
    }
    for (k = 0; k + 1 < pts; k++) SEG(px[k], py[k], px[k + 1], py[k + 1]);
    if (accent) SEG(px[0], 0, px[0], h);
    break; }
  case SHX_SUN: n = arcseg(seg, n, max, cx, cy, cx * shape_adj(0, 25000) / 50000, cy * shape_adj(0, 25000) / 50000, 0, 3600, 24); break;
  case SHX_BRACKETPAIR: {
    i32 r2 = (i32)((long long)s * shape_adj(0, 16667) / 100000);
    n = arcseg(seg, n, max, w - r2, r2, r2, r2, 2700, 3600, 8); SEG(w, r2, w, h - r2); n = arcseg(seg, n, max, w - r2, h - r2, r2, r2, 0, 900, 8);
    break; }
  case SHX_BRACEPAIR: {
    i32 r2 = (i32)((long long)s * shape_adj(0, 8333) / 100000);
    n = arcseg(seg, n, max, w - 2 * r2, r2, r2, r2, 2700, 3600, 6); SEG(w - r2, r2, w - r2, cy - r2); n = arcseg(seg, n, max, w, cy - r2, r2, r2, 1800, 900, 6);
    n = arcseg(seg, n, max, w, cy + r2, r2, r2, 2700, 1800, 6); SEG(w - r2, cy + r2, w - r2, h - r2); n = arcseg(seg, n, max, w - 2 * r2, h - r2, r2, r2, 0, 900, 6);
    break; }
  case SHX_RIBBON: case SHX_RIBBON2: {
    /* the middle's edges over the ends */
    i32 m0 = (i32)((long long)w * (100000 - shape_adj(1, 50000)) / 200000), f = h / 6, e = h * 5 / 6;
    if (shape == SHX_RIBBON2) { f = h - f; e = h - e; }
    SEG(m0, f, m0, e); SEG(w - m0, f, w - m0, e);
    break; }
  case SHX_LRRIBBON: SEG(cx, h * 45 / 100, cx, h * 55 / 100); break;
  case SHX_VSCROLL: case SHX_HSCROLL: {
    int tr = shape == SHX_HSCROLL;
    i32 bw = tr ? h : w, bh = tr ? w : h, q = (i32)((long long)MIN2(bw, bh) * shape_adj(0, 12500) / 200000), a = n;
    u32 k;
    SEG(q, 2 * q, bw - q, 2 * q); SEG(q, 2 * q, q, bh - 2 * q); SEG(q, bh - 2 * q, bw - q, bh - 2 * q);
    n = arcseg(seg, n, max, bw - q, q, q / 2, q / 2, 0, 3600, 8); n = arcseg(seg, n, max, q, bh - q, q / 2, q / 2, 0, 3600, 8);
    if (tr) for (k = (u32)a; k < n; k++) { i32 x0 = seg[4 * k], x1 = seg[4 * k + 2]; seg[4 * k] = seg[4 * k + 1]; seg[4 * k + 1] = x0; seg[4 * k + 2] = seg[4 * k + 3]; seg[4 * k + 3] = x1; }
    break; }
  case SHX_FUNNEL: n = arcseg(seg, n, max, cx, h / 8, cx, h / 8, 0, 1800, 24); n = arcseg(seg, n, max, cx, h / 8, cx * 9 / 10, h / 10, 0, 3600, 24); break;
  case SHX_STRIPED: SEG(0, cy - h / 4, s / 32, cy - h / 4); SEG(s / 32, cy - h / 4, s / 32, cy + h / 4); SEG(s / 32, cy + h / 4, 0, cy + h / 4); SEG(0, cy + h / 4, 0, cy - h / 4);
    SEG(s / 16, cy - h / 4, s / 8, cy - h / 4); SEG(s / 8, cy - h / 4, s / 8, cy + h / 4); SEG(s / 8, cy + h / 4, s / 16, cy + h / 4); SEG(s / 16, cy + h / 4, s / 16, cy - h / 4); break;
  default: break;
  }
  return n;
}
#undef SEG

/* ------------------------------------------------------------------ icons */
/* Quill's own drawings, 16 x 16 like the ribbon's (theme.c's language: L line, R box, F filled box,
   O circle, E filled circle, P lines through points, and here Q a filled polygon; "cw" cuts out what
   follows until the next colour) */
typedef struct { const char *name; u8 cat; const char *src; } ObjIcon;
const char *const objicon_category[IC_CAT_N] = { "Arrows", "Office", "People", "Communication", "Nature", "Symbols" };
static const ObjIcon icons[] = {
  /* arrows */
  { "Arrow Right", 0, "Q 7 1 6 8 6 8 2 14 8 8 14 8 10 1 10" },
  { "Arrow Left", 0, "Q 7 15 6 8 6 8 2 2 8 8 14 8 10 15 10" },
  { "Arrow Up", 0, "Q 7 6 15 6 8 2 8 8 2 14 8 10 8 10 15" },
  { "Arrow Down", 0, "Q 7 6 1 6 8 2 8 8 14 14 8 10 8 10 1" },
  { "Refresh", 0, "O 8 8 6 cw F 9 1 15 7 ci Q 3 9 1 15 1 15 7" },
  { "Expand", 0, "Q 3 1 1 6 1 1 6 Q 3 15 15 10 15 15 10 L 2 2 6 6 L 3 2 6 5 L 2 3 5 6 L 14 14 10 10 L 13 14 10 11 L 14 13 11 10" },
  { "Download", 0, "Q 7 6 1 10 1 10 7 13 7 8 12 3 7 6 7 F 1 14 15 15" },
  { "Upload", 0, "Q 7 6 13 10 13 10 7 13 7 8 2 3 7 6 7 F 1 14 15 15" },
  /* office */
  { "Document", 1, "Q 5 3 1 10 1 13 4 13 15 3 15 cw F 5 6 11 6 F 5 9 11 9 F 5 12 9 12" },
  { "Folder", 1, "Q 6 1 3 6 3 7 5 15 5 15 14 1 14" },
  { "Calendar", 1, "F 1 2 15 4 R 1 2 15 15 F 4 1 5 3 F 11 1 12 3 F 4 7 5 8 F 7 7 8 8 F 10 7 11 8 F 4 10 5 11 F 7 10 8 11 F 10 10 11 11" },
  { "Clock", 1, "O 8 8 7 L 8 8 8 3 L 8 8 11 10" },
  { "Briefcase", 1, "F 1 5 15 14 R 5 2 10 5 cw F 1 8 15 8" },
  { "Chart", 1, "F 2 9 4 14 F 6 5 8 14 F 10 7 12 14 F 1 15 15 15" },
  { "Pie Chart", 1, "E 8 8 7 cw Q 3 8 8 8 0 16 8" },
  { "Pencil", 1, "Q 5 10 2 14 6 6 14 2 14 2 10 cw L 9 3 13 7" },
  { "Lightbulb", 1, "E 8 6 5 F 6 10 10 12 F 6 13 10 13 F 7 15 9 15" },
  { "Printer", 1, "F 4 1 12 4 F 1 5 15 11 F 4 9 12 15 cw F 5 10 11 14 ci L 6 11 10 11 L 6 13 10 13" },
  /* people */
  { "Person", 2, "E 8 4 3 Q 6 2 15 3 10 6 8 10 8 13 10 14 15" },
  { "People", 2, "E 5 5 2 E 11 5 2 Q 5 1 13 2 9 8 9 9 13 1 13 Q 5 7 13 8 9 14 9 15 13 7 13" },
  { "Handshake", 2, "Q 6 1 7 5 4 9 7 11 9 9 11 4 11 Q 5 15 7 11 4 7 7 9 9 15 11" },
  { "Heart", 2, "E 5 6 3 E 11 6 3 Q 3 2 7 14 7 8 14" },
  { "Smile", 2, "O 8 8 7 E 6 6 1 E 10 6 1 P 5 4 10 6 12 10 12 12 10" },
  { "Thumbs Up", 2, "F 1 7 4 15 Q 7 5 7 8 1 10 1 10 6 15 6 14 15 5 15" },
  /* communication */
  { "Speech", 3, "Q 7 1 2 15 2 15 11 8 11 4 15 5 11 1 11" },
  { "Envelope", 3, "R 1 3 15 13 P 3 1 3 8 9 15 3" },
  { "Phone", 3, "Q 9 3 1 6 1 7 5 5 7 9 11 11 9 15 10 15 13 12 15 Q 4 3 1 1 3 1 6 3 4" },
  { "Mobile", 3, "F 4 1 12 15 cw F 5 3 11 11 ci E 8 13 1" },
  { "Wi-Fi", 3, "P 5 1 6 4 3 8 2 12 3 15 6 P 5 3 9 5 7 8 6 11 7 13 9 E 8 12 2" },
  { "Megaphone", 3, "Q 5 2 6 11 2 11 14 2 10 F 3 10 5 14" },
  { "Globe", 3, "O 8 8 7 L 1 8 15 8 L 8 1 8 15 P 5 8 1 5 4 4 8 5 12 8 15 P 5 8 1 11 4 12 8 11 12 8 15" },
  { "Link", 3, "R 1 6 9 10 R 7 6 15 10 F 6 7 10 9" },
  /* nature */
  { "Sun", 4, "E 8 8 3 L 8 1 8 3 L 8 13 8 15 L 1 8 3 8 L 13 8 15 8 L 3 3 4 4 L 12 12 13 13 L 13 3 12 4 L 3 13 4 12" },
  { "Cloud", 4, "E 5 10 3 E 9 7 4 E 12 10 3 F 5 10 12 13" },
  { "Rain", 4, "E 5 6 3 E 9 4 3 E 12 6 3 F 5 6 12 9 L 4 11 3 14 L 8 11 7 14 L 12 11 11 14" },
  { "Snowflake", 4, "L 8 1 8 15 L 2 4 14 12 L 2 12 14 4 L 6 2 8 4 L 10 2 8 4 L 6 14 8 12 L 10 14 8 12" },
  { "Tree", 4, "Q 3 8 1 14 9 2 9 Q 3 8 5 15 13 1 13 F 7 13 9 15" },
  { "Leaf", 4, "Q 6 2 14 3 6 8 2 14 2 13 9 7 14 L 1 15 9 7" },
  { "Flower", 4, "E 8 4 2 E 4 7 2 E 12 7 2 E 6 11 2 E 10 11 2 cw E 8 8 1 ci F 7 12 9 15" },
  { "Mountain", 4, "Q 3 0 15 6 3 12 15 Q 3 7 15 11 7 16 15" },
  /* symbols */
  { "Star", 5, "Q 10 8 1 10 6 15 6 11 9 13 15 8 11 3 15 5 9 1 6 6 6" },
  { "Check", 5, "Q 6 1 8 3 6 6 9 13 2 15 4 6 13" },
  { "Cross", 5, "Q 12 1 3 3 1 8 6 13 1 15 3 10 8 15 13 13 15 8 10 3 15 1 13 6 8" },
  { "Warning", 5, "Q 3 8 1 15 15 1 15 cw F 7 5 9 10 F 7 12 9 13" },
  { "Information", 5, "E 8 8 7 cw F 7 7 9 12 E 8 4 1" },
  { "Question", 5, "E 8 8 7 cw P 5 5 6 6 4 10 4 11 6 8 8 L 8 9 8 10 E 8 12 1" },
  { "Lock", 5, "F 2 7 14 15 P 6 4 7 4 3 6 1 10 1 12 3 12 7 cw E 8 11 1" },
  { "Flag", 5, "F 2 1 3 15 Q 6 3 1 14 1 11 4 14 7 3 7 3 1" },
  { "Location", 5, "E 8 6 5 Q 3 4 9 12 9 8 15 cw E 8 6 2" },
  { "Gear", 5, "E 8 8 5 F 7 1 9 15 F 1 7 15 9 Q 4 3 2 2 3 13 14 14 13 Q 4 13 2 14 3 3 14 2 13 cw E 8 8 2" },
  { "Trophy", 5, "Q 6 4 1 12 1 12 6 8 9 4 6 4 1 F 7 9 9 12 F 5 13 11 15 P 4 4 3 1 3 1 5 4 7 P 4 12 3 15 3 15 5 12 7" },
  { "Music", 5, "E 4 13 2 E 12 11 2 F 5 3 6 13 F 13 1 14 11 Q 4 5 3 14 1 14 3 5 5" },
};
#define NICONS ((int)(sizeof icons / sizeof icons[0]))
int objicon_count(void) { return NICONS; }
const char *objicon_name(int i) { return i >= 0 && i < NICONS ? icons[i].name : ""; }
int objicon_cat(int i) { return i >= 0 && i < NICONS ? icons[i].cat : 0; }
const char *objicon_src(int i) { return i >= 0 && i < NICONS ? icons[i].src : ""; }
int objicon_find(const char *name)
{
  int i;
  for (i = 0; i < NICONS; i++) if (!strcmp(icons[i].name, name)) return i;
  return -1;
}
