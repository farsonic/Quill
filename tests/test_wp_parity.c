/* test_wp_parity.c - the native tests of the parity work of 2026-12-30 (docs/wordcraft-gap.md: the lines
   marked "parity"): what WordCraft 402187ea has that Quill hadn't. Checks with ok() (tests/testutil.h);
   coretest.c's main() calls test_wp_parity() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/spell.h"
#include "../core/edit.h"
#include "../core/inspect.h"
#include "../core/layout.h"
#include "../core/table.h"
#include "../core/fmtio.h"
#include "../core/math.h"
#include "../core/merge.h"
#include "../core/picfmt.h"
#include "../core/image.h"
#include "../core/field.h"

/* Options > Proofing: words in capitals, Internet and file addresses */
static void spelling_options(void)
{
  static const char words[] = "apple\nbanana\nthe\nsee\nat\n";
  static const char *const addr[] = { "https://example.org/a/b", "www.example.com", "ann@example.org", "Work:Docs/Report.docx", "/usr/share/dict", "RAM:x.txt" };
  static const char *const plain[] = { "apple", "end.", "Note:", "a/b", "and/or" };
  Spell s;
  u32 ws, we, end;
  size_t k;
  const char *t = "see NASA at https://example.org/x and ann@example.org";
  memset(&s, 0, sizeof s);
  ok("spelling options: the word list", spell_load_mem(&s, words, sizeof words - 1));
  ok("spelling options: capitals marked by default", !spell_ok(&s, "NASA", 4));
  spell_ignore_upper = 1;
  ok("spelling options: Ignore words in UPPERCASE", spell_ok(&s, "NASA", 4) && spell_ok(&s, "\xc3\x89" "COLE", 6) && !spell_ok(&s, "Nasa", 4) && !spell_ok(&s, "\xc3\xa9" "cole", 6));
  spell_ignore_upper = 0;
  for (k = 0; k < sizeof addr / sizeof addr[0]; k++) {
    char w[80];
    snprintf(w, sizeof w, "spelling options: \"%s\" is an address", addr[k]);
    ok(w, spell_is_address(addr[k], (u32)strlen(addr[k]), 0, 1, &end) && end == strlen(addr[k]));
  }
  for (k = 0; k < sizeof plain / sizeof plain[0]; k++) {
    char w[80];
    snprintf(w, sizeof w, "spelling options: \"%s\" is no address", plain[k]);
    ok(w, !spell_is_address(plain[k], (u32)strlen(plain[k]), 0, 1, &end));
  }
  /* the words found: with the option the addresses' parts are passed over */
  {
    int n = 0, m = 0;
    u32 o = 0;
    while (spell_word_at(t, (u32)strlen(t), o, &ws, &we)) { n++; o = we; }
    spell_ignore_addr = 1;
    o = 0;
    while (spell_word_at(t, (u32)strlen(t), o, &ws, &we)) { m++; o = we; }
    spell_ignore_addr = 0;
    ok("spelling options: Ignore Internet and file addresses skips their words", n == 11 && m == 4);
  }
  spell_free(&s);
}

/* Options > Save: personal information taken out on each save (w:removePersonalInformation) */
static void remove_personal(void)
{
  Doc *d = doc_new(), *b;
  Pos c = P(0, 0);
  char path[64];
  doc_insert(d, &c, "Some text", 9, NULL);
  strcpy(d->author, "Ann Example");
  doc_comment(d, P(0, 0), P(0, 4), "Mine", "Ann Example", "AE", "2026-12-30T10:00:00Z");
  b = docx_again(d, NULL);
  ok("remove personal information: off, the author kept", b && !strcmp(b->author, "Ann Example") && !b->removepi);
  doc_free(b);
  d->removepi = 1;
  b = docx_again(d, NULL);
  ok("remove personal information: the setting kept", b && b->removepi == 1);
  doc_free(b);
  strcpy(path, "/tmp/quill_rpi_test.docx");
  ok("remove personal information: saved", doc_save_file(d, path));
  ok("remove personal information: the author and the comment's taken out on save", strcmp(d->author, "Ann Example") && d->ncomments == 1 && strcmp(d->comments[0].author, "Ann Example"));
  remove(path);
  doc_free(d);
}

Doc *wp9_mini_docx(const char *body, const char *styles);      /* (test_wp9.c) */
char *wp9_saved_xml(Doc *d, const char *part);

/* tracked changes dated in local time (w:date) and in UTC (w16du:dateUtc), WordCraft #6851 */
static void change_dates(void)
{
  char t[32], *x;
  Doc *d;
  Ed e;
  ok("change dates: an hour back", iso_shift("2026-12-30T10:05:00Z", -60, t) && !strcmp(t, "2026-12-30T09:05:00Z"));
  ok("change dates: over midnight and a year", iso_shift("2026-12-31T23:30:00Z", 60, t) && !strcmp(t, "2027-01-01T00:30:00Z"));
  ok("change dates: back over the 1st of March of a leap year", iso_shift("2028-03-01T00:10:00Z", -30, t) && !strcmp(t, "2028-02-29T23:40:00Z"));
  ok("change dates: not a time", !iso_shift("yesterday", 10, t));
  d = doc_new();
  memset(&e, 0, sizeof e);
  e.doc = d; e.track = 1; e.author = "Ann"; e.date = "2026-12-30T10:05:00Z";
  ed_insert_text(&e, "new", 3);
  docx_utc_offset = 60;
  x = wp9_saved_xml(d, "word/document.xml");
  ok("change dates: w:date as kept and w16du:dateUtc an hour before", x && strstr(x, "w:date=\"2026-12-30T10:05:00Z\" w16du:dateUtc=\"2026-12-30T09:05:00Z\"") && strstr(x, "mc:Ignorable=\"w14 w16du\""));
  free(x);
  doc_free(d);
  d = wp9_mini_docx("<w:p><w:ins w:id=\"1\" w:author=\"Bo\" w16du:dateUtc=\"2026-12-30T23:00:00Z\"><w:r><w:t>x</w:t></w:r></w:ins></w:p>", NULL);
  ok("change dates: only w16du:dateUtc read as local time", d && d->nrevs == 1 && !strcmp(d->revs[0].date, "2026-12-31T00:00:00Z"));
  doc_free(d);
  docx_utc_offset = 0;
}

/* wrapping on one side only (wp:wrapText), wrap through, an object's title (alt text) */
static void wrap_sides(void)
{
  static const char *T = "Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et dolore magna aliqua. ";
  Doc *d = doc_new(), *b;
  Pos c = doc_start(d);
  Layout *L;
  int k, i, side;
  char ref[8];
  for (i = 0; i < 12; i++) doc_insert(d, &c, T, (u32)strlen(T), NULL);
  k = doc_add_shape(d, SH_RECT, 3000, 2000);
  d->images[k].wrap = WRAP_SQUARE; d->images[k].hrel = POS_MARGIN; d->images[k].halign = PA_CENTER; d->images[k].vrel = POS_PARA; d->images[k].y = 0;
  pic_utf8(ref, k);
  c = doc_start(d);
  doc_insert(d, &c, ref, 4, NULL);
  L = lay_new(d, &fs);
  lay_update(L);
  for (side = WS_BOTH; side <= WS_RIGHT; side++) {
    u32 ln, beside = 0, left = 0, right = 0;
    d->images[k].wrapside = (u8)side;
    L->pl[0].ver = 0;
    lay_update(L);
    for (ln = 0; ln < L->pl[0].nlines; ln++) {
      Placed *pc = &L->placed[L->pl[0].placed0 + ln];
      Line *li = &L->pl[0].lines[ln];
      i32 x0 = d->page.left + pc->x + li->left, x1 = x0 + li->width;
      if (pc->y + li->height > L->floats[0].y + 2000 || !li->width) continue;
      beside++;
      if (x1 <= L->floats[0].x) left++;
      if (x0 >= L->floats[0].x + L->floats[0].w) right++;
    }
    if (side == WS_BOTH) ok("wrap sides: both sides: lines beside it, clear of it", beside >= 4 && left + right == beside);
    if (side == WS_LEFT) ok("wrap sides: left only: every line beside it on its left", beside >= 2 && left == beside);
    if (side == WS_RIGHT) ok("wrap sides: right only: every line beside it on its right", beside >= 2 && right == beside);
  }
  lay_free(L);
  d->images[k].wrapside = WS_LARGEST; d->images[k].wrap = WRAP_TIGHT; d->images[k].wrapthrough = 1;
  strcpy(d->images[k].title, "A box");
  b = docx_again(d, NULL);
  ok("wrap sides: largest, through and the title saved and read back", b && b->nimages == 1 && b->images[0].wrapside == WS_LARGEST && b->images[0].wrap == WRAP_TIGHT &&
     b->images[0].wrapthrough && !strcmp(b->images[0].title, "A box"));
  doc_free(b);
  doc_free(d);
}

/* LaTeX: written as WordCraft writes it, and read back */
extern const DocFormat fmt_latex;
static void latex(void)
{
  static const char *const words[] = { "Main Heading", "Second Level", "Some bold and italic text with a link.", "first", "second", "A quoted line." };
  static const char src[] =
    "% a test\n\\documentclass{article}\n\\title{The Title}\n\\author{Ada Writer}\n\\begin{document}\n\\maketitle\n"
    "\\section*{Intro}\nSome \\textbf{bold} and \\emph{italic} text, 50\\% off \\& more~here.\\footnote{A note.}\n\n"
    "\\subsection{Lists}\n\\begin{itemize}\n\\item one\n\\item two\n\\begin{enumerate}\n\\item inner\n\\end{enumerate}\n\\end{itemize}\n\n"
    "Inline $x^2+1$ and display:\n\\[\\frac{a}{b}\\]\n"
    "\\begin{tabular}{|l|r|}\n\\hline\nA & B \\\\\n\\hline\nC & D \\\\\n\\hline\n\\end{tabular}\n\n"
    "See \\href{https://example.org/x}{the site} -- or --- not.\n\\newpage\nLast page.\n\\end{document}\n";
  Doc *d = doc_new(), *b;
  Pos c = P(0, 0);
  size_t n;
  u8 *out;
  char *t;
  int i, k;
  unsigned lost = 0;
  char err[200] = "";
  for (i = 0; i < 6; i++) { if (i) doc_insert(d, &c, "\n", 1, NULL); doc_insert(d, &c, words[i], (u32)strlen(words[i]), NULL); }
  doc_apply_style(d, 0, 0, fmt_heading_style(d, 1));
  doc_apply_style(d, 1, 1, fmt_heading_style(d, 2));
  doc_toggle(d, P(2, 5), P(2, 9), CF_BOLD);
  doc_toggle(d, P(2, 14), P(2, 20), CF_ITALIC);
  {
    CharFmt f;
    memset(&f, 0, sizeof f);
    f.link = (u16)doc_link(d, "https://example.com/x");
    doc_format(d, P(2, 31), P(2, 37), CM_LINK, &f);
  }
  k = doc_new_list(d, 0);
  { ParaFmt pf; memset(&pf, 0, sizeof pf); pf.list = (u16)k; doc_para_format(d, 3, 3, PM_LIST, &pf); }
  k = doc_new_list(d, 1);
  { ParaFmt pf; memset(&pf, 0, sizeof pf); pf.list = (u16)k; doc_para_format(d, 4, 4, PM_LIST, &pf); }
  doc_apply_style(d, 5, 5, fmt_quote_style(d));
  c = doc_end_pos(d);
  doc_insert(d, &c, "\n", 1, NULL);
  tbl_insert(d, &c, 2, 2, 6000);
  for (i = 0; i < (int)d->np; i++) if (d->p[i]->pf.cell.table) { Pos q = P((u32)i, 0); doc_insert(d, &q, "cell", 4, NULL); }
  strcpy(d->title, "Sample Title"); strcpy(d->author, "Ada Writer");
  out = fmt_latex.save(d, &n);
  t = out ? (char *)malloc(n + 1) : NULL;
  if (t) { memcpy(t, out, n); t[n] = 0; }
  ok("latex: written", t && !strncmp(t, "% Written by Quill", 18) && strstr(t, "\\documentclass{article}"));
  ok("latex: headings", t && strstr(t, "\\section*{Main Heading}") && strstr(t, "\\subsection*{Second Level}"));
  ok("latex: bold, italic, a link", t && strstr(t, "\\textbf{bold}") && strstr(t, "\\textit{italic}") && strstr(t, "\\href{https://example.com/x}{a link}"));
  ok("latex: lists, a quote, a table", t && strstr(t, "\\begin{itemize}") && strstr(t, "\\begin{enumerate}") && strstr(t, "\\begin{quote}") && strstr(t, "\\begin{tabular}") && strstr(t, "\\begin{center}"));
  ok("latex: pdftitle and pdfauthor, the end", t && strstr(t, "pdftitle={Sample Title}") && strstr(t, "pdfauthor={Ada Writer}") && strstr(t, "\\end{document}\n"));
  /* read back: the same paragraphs' words */
  b = t ? fmt_latex.load((const u8 *)t, n, &lost, err, sizeof err) : NULL;
  ok("latex: read back", b && b->np >= 6 && !strcmp(b->p[0]->t, "Main Heading") && fmt_heading_level(b, b->p[0]->pf.style) == 1 && fmt_heading_level(b, b->p[1]->pf.style) == 2 &&
     !strcmp(b->p[2]->t, words[2]) && (para_fmt_at(b->p[2], 6)->flags & CF_BOLD) && (para_fmt_at(b->p[2], 15)->flags & CF_ITALIC) && para_fmt_at(b->p[2], 34)->link && !para_fmt_at(b->p[2], 29)->link);
  if (b) { u32 j, inl = 0; for (j = 0; j < b->np; j++) if (b->p[j]->pf.cell.table) inl++; ok("latex: the table read back", inl == 4); }
  doc_free(b);
  free(t); free(out);
  doc_free(d);
  /* a LaTeX file of its own */
  ok("latex: known by its \\documentclass", fmt_latex.sniff((const u8 *)src, sizeof src - 1));
  b = fmt_latex.load((const u8 *)src, sizeof src - 1, &lost, err, sizeof err);
  ok("latex: read", b != NULL);
  if (b) {
    u32 j, maths = 0, cells = 0, items = 0;
    int title = -1, intro = -1, some = -1, last = -1;
    for (j = 0; j < b->np; j++) {
      const char *x = b->p[j]->t;
      u32 o;
      for (o = 0; o + 4 <= b->p[j]->len; o++) if (IS_MATH(x + o)) maths++;
      if (b->p[j]->pf.cell.table) cells++;
      if (b->p[j]->pf.list) items++;
      if (!strcmp(x, "The Title")) title = (int)j;
      if (!strcmp(x, "Intro")) intro = (int)j;
      if (!strncmp(x, "Some bold and italic text, 50% off & more", 41)) some = (int)j;
      if (!strcmp(x, "Last page.")) last = (int)j;
    }
    ok("latex: title and author", !strcmp(b->title, "The Title") && !strcmp(b->author, "Ada Writer") && title >= 0 && !strcmp(b->styles[b->p[title]->pf.style].id, "Title"));
    ok("latex: a heading, bold and italic, escapes", intro >= 0 && fmt_heading_level(b, b->p[intro]->pf.style) == 1 && some >= 0 &&
       (para_fmt_at(b->p[some], 5)->flags & CF_BOLD) && (para_fmt_at(b->p[some], 14)->flags & CF_ITALIC) && strstr(b->p[some]->t, "more\xc2\xa0here."));
    ok("latex: the footnote", b->nnotes == 1 && b->notes[0].np && !strcmp(b->notes[0].p[0]->t, "A note."));
    ok("latex: lists, two equations, a table of four cells", items == 3 && maths == 2 && cells == 4);
    ok("latex: dashes, the link, the page break", last >= 0 && b->p[last]->pf.pagebreak);
    for (j = 0; j < b->np; j++) if (strstr(b->p[j]->t, "the site")) ok("latex: the link and the dashes", strstr(b->p[j]->t, "\xe2\x80\x93 or \xe2\x80\x94 not.") && para_fmt_at(b->p[j], (u32)(strstr(b->p[j]->t, "the site") - b->p[j]->t))->link);
    {
      Doc *again;
      unsigned l2 = 0;
      again = docx_again(b, &l2);
      ok("latex: what was read saves as .docx", again && again->np == b->np);
      doc_free(again);
    }
    doc_free(b);
  } else printf("  %s\n", err);
}

/* .ods and .xls as mail-merge recipient lists (LibreOffice's of tests' own CSV) */
static void merge_sheets(void)
{
  static const char *const files[] = { "tests/data/merge-lo.ods", "tests/data/merge-lo.xls" };
  int f;
  for (f = 0; f < 2; f++) {
    char err[200] = "", w[160];
    MergeData *m = md_load_file(files[f], err, sizeof err);
    snprintf(w, sizeof w, "merge from %s: four columns, three recipients", files[f]);
    ok(w, m && m->ncols == 4 && m->nrows == 3 && !strcmp(m->cols[0], "Name") && !strcmp(m->cols[3], "Note"));
    if (!m) { printf("  %s\n", err); continue; }
    snprintf(w, sizeof w, "merge from %s: the cells' text (numbers as shown, accents, commas)", files[f]);
    ok(w, md_col(m, "City") == 1 && !strcmp(m->cell[0][0], "Ann Example") && !strcmp(m->cell[1][1], "K\xc3\xb6ln") && !strcmp(m->cell[0][2], "12.5") &&
       !strcmp(m->cell[2][2], "1000000") && !strcmp(m->cell[0][3], "first, with comma") && !strcmp(m->cell[1][3], ""));
    md_free(m);
  }
  {
    /* damaged copies: read safely (ASan watches) */
    size_t n, k;
    u8 *orig = file_read("tests/data/merge-lo.xls", &n), *b = orig ? (u8 *)malloc(n) : NULL;
    unsigned seed = 12345;
    int t, safe = 1;
    for (t = 0; b && t < 300; t++) {
      char err[200];
      MergeData *m;
      memcpy(b, orig, n);
      for (k = 0; k < 8; k++) { seed = seed * 1103515245u + 12345u; b[(seed >> 8) % n] = (u8)(seed >> 3); }
      m = md_load_xls(b, n, err, sizeof err);
      md_free(m);
    }
    ok("merge from .xls: 300 damaged copies read safely", safe && b);
    free(b); free(orig);
  }
}

/* WebP pictures (Easel's decoder): known, drawn, saved in a .docx as PNG */
static void webp_pictures(void)
{
  static const char *const files[] = { "tests/data/disc-lossless.webp", "tests/data/disc-lossy.webp" };
  size_t pn;
  u8 *png = file_read("tests/data/disc-rgba.raw", &pn);      /* (the PNG they were made from, as Pillow reads it) */
  Rgba ref;
  int f;
  memset(&ref, 0, sizeof ref);
  ref.w = ref.h = 64; ref.px = png;
  ok("webp: the picture they were made from", png && pn == 64 * 64 * 4);
  for (f = 0; f < 2; f++) {
    size_t n;
    u8 *d = file_read(files[f], &n);
    u32 w = 0, h = 0;
    Rgba im;
    char what[120];
    memset(&im, 0, sizeof im);
    snprintf(what, sizeof what, "webp: %s known, 64 x 64", files[f]);
    ok(what, d && picfmt_info(d, (u32)n, &w, &h) == IMG_WEBP && w == 64 && h == 64);
    snprintf(what, sizeof what, "webp: %s decoded%s", files[f], f ? " (lossy: close to the original)" : " (lossless: the same pixels)");
    if (d && picfmt_rgba(d, (u32)n, &im) && im.w == 64 && im.h == 64 && ref.px) {
      long diff = 0, k;
      for (k = 0; k < 64L * 64 * 4; k++) { int dd = im.px[k] - ref.px[k]; diff += dd < 0 ? -dd : dd; }
      ok(what, f ? diff / (64L * 64 * 4) < 12 : diff == 0);
    } else ok(what, 0);
    pic_rgba_free(&im);
    if (d) {
      Doc *doc = doc_new(), *b;
      Pos c = P(0, 0);
      char t[8];
      int k = doc_add_image(doc, d, (u32)n, 0, 0);     /* (takes d) */
      if (k >= 0) { pic_utf8(t, k); doc_insert(doc, &c, t, 4, NULL); }
      b = docx_again(doc, NULL);
      snprintf(what, sizeof what, "webp: %s put in, saved in a .docx as a PNG", files[f]);
      ok(what, k >= 0 && doc->images[k].type == IMG_WEBP && b && b->nimages == 1 && b->images[0].type == IMG_PNG && b->images[0].pw == 64);
      doc_free(b); doc_free(doc);
    }
  }
  free(png);
}

/* Read Aloud's Skip citations: the text without a citation's result */
static void skip_citations(void)
{
  Doc *d = doc_new();
  Pos c = P(0, 0);
  FieldEnv env;
  char out[200];
  u32 n;
  field_env(&env);
  doc_insert(d, &c, "As shown ", 9, NULL);
  ok("skip citations: a citation put in", field_insert_result(d, &c, " CITATION Ann26 \\l 2057 ", "(Ann, 2026)", &env, NULL) >= 0);
  doc_insert(d, &c, ", it works.", 11, NULL);
  n = field_text_without(d, d->p[0]->t, d->p[0]->len, "CITATION", out, sizeof out);
  ok("skip citations: left out", n == strlen(out) && !strcmp(out, "As shown , it works."));
  field_text_without(d, d->p[0]->t, d->p[0]->len, NULL, out, sizeof out);
  ok("skip citations: kept without the option, the marks gone", !strcmp(out, "As shown (Ann, 2026), it works."));
  doc_free(d);
}

void test_wp_parity(void)
{
  skip_citations();
  webp_pictures();
  merge_sheets();
  latex();
  wrap_sides();
  change_dates();
  spelling_options();
  remove_personal();
}
