/* test_wp_mdfix.c - Markdown fixes from the 0.16-test3 feedback: YAML front matter (title, author,
   subtitle into the properties and Title/Subtitle paragraphs, other keys not in the body), space
   after a code block, inline code as the HTML Code character style a size under the body, captions
   from a picture's alt text, code blocks inside list items (indented, no number, the list going on),
   pictures written back by the file they came from. Files go to /tmp. coretest.c's main() calls
   test_wp_mdfix() */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "testutil.h"
#include "../core/docx.h"
#include "../core/info.h"
#include "../core/fmtio.h"
#include "../core/layout.h"
#include "../core/charfx.h"
#include "../core/table.h"

static Doc *md_file(const char *path, const char *text)
{
  char err[200];
  unsigned lost = 0;
  if (!file_write(path, (const u8 *)text, strlen(text))) return NULL;
  return doc_load_file(path, &lost, err, sizeof err);
}
static char *md_out(Doc *d, const char *path)
{
  size_t n;
  if (!doc_save_file(d, path)) return NULL;
  return (char *)file_read(path, &n);
}
static int style_is(Doc *d, u32 i, const char *id) { return i < d->np && d->p[i]->pf.style < d->nstyles && !strcmp(d->styles[d->p[i]->pf.style].id, id); }

static void front_matter(void)
{
  Doc *d = md_file("/tmp/quill_md_fm.md", "---\ntitle: \"A Guide: to Things\"\nsubtitle: Second edition\nauthor:\n  - First Writer\n  - Second Writer\n"
                   "description: What it covers\nkeywords: [one, two]\ndate: 2026-12-30\nlang: en-GB\n---\n\n# Start\n\nBody text.\n");
  char *t, *o;
  ok("md front matter: read", d != NULL);
  if (!d) return;
  t = all(d);
  ok("md front matter: title and author in the properties", !strcmp(d->title, "A Guide: to Things") && !strcmp(d->author, "First Writer; Second Writer"));
  ok("md front matter: description, keywords, subtitle as subject", !strcmp(info_str(d, IP_DESCRIPTION), "What it covers") &&
     !strcmp(info_str(d, IP_KEYWORDS), "one, two") && !strcmp(info_str(d, IP_SUBJECT), "Second edition"));
  ok("md front matter: Title and Subtitle paragraphs", style_is(d, 0, "Title") && !strcmp(d->p[0]->t, "A Guide: to Things") &&
     style_is(d, 1, "Subtitle") && !strcmp(d->p[1]->t, "Second edition") && style_is(d, 2, "Heading1"));
  ok("md front matter: no rule, no keys in the body", t && !strstr(t, "date") && !strstr(t, "lang") && !strstr(t, "---") && d->p[0]->pf.bstyle[PE_BOTTOM] == PB_NONE);
  free(t);
  o = md_out(d, "/tmp/quill_md_fm2.md");
  ok("md front matter: written back", o && !strncmp(o, "---\ntitle: \"A Guide: to Things\"\nsubtitle: \"Second edition\"\nauthor: \"First Writer; Second Writer\"\n", 95) &&
     strstr(o, "---\n\n# Start") && !strstr(o, "# A Guide"));
  doc_free(d);
  d = o ? md_file("/tmp/quill_md_fm3.md", o) : NULL;
  ok("md front matter: round trip", d && !strcmp(d->title, "A Guide: to Things") && style_is(d, 0, "Title") && style_is(d, 1, "Subtitle") && style_is(d, 2, "Heading1"));
  doc_free(d); free(o);
  /* not front matter: a rule at the top, then a paragraph */
  d = md_file("/tmp/quill_md_fm4.md", "---\n\nJust text after a rule.\n");
  ok("md front matter: a rule alone isn't one", d && !d->title[0] && d->p[0]->pf.bstyle[PE_BOTTOM] != PB_NONE);
  doc_free(d);
  d = md_file("/tmp/quill_md_fm5.md", "---\nNot a key line\n---\n");
  ok("md front matter: lines without keys aren't one", d && !d->title[0]);
  doc_free(d);
}
static void code_blocks(void)
{
  Doc *d = md_file("/tmp/quill_md_code.md", "Before.\n\n```\nline one\nline two\n```\nAfter the block.\n\nSome `inline code` here.\n");
  u32 i;
  int k;
  if (!d) { ok("md code: read", 0); return; }
  for (i = 0; i < d->np && strcmp(d->p[i]->t, "line two"); i++) {}
  ok("md code: the block's last line has Normal's space after", i + 1 < d->np && d->p[i]->pf.after == d->styles[0].pf.after && d->styles[0].pf.after > 0);
  ok("md code: its other lines sit together", i > 0 && d->p[i - 1]->pf.after == 0);
  k = doc_style(d, "HTMLCode");
  ok("md inline code: the HTML Code character style", k > 0 && d->styles[k].type == ST_CHAR && !strcmp(d->fonts[d->styles[k].cf.font], "Courier New") &&
     d->styles[k].cf.size == d->styles[0].cf.size - 4);
  {
    Para *p = d->p[d->np - 1];
    u32 at = (u32)(strstr(p->t, "inline") - p->t);
    const CharFmt *f = para_fmt_at(p, at);
    ok("md inline code: runs in it, two points under the body", f->cstyle == k && f->size == d->styles[0].cf.size - 4 && para_fmt_at(p, 0)->size == d->styles[0].cf.size);
  }
  {
    char *o = md_out(d, "/tmp/quill_md_code2.md");
    ok("md inline code: written back as a code span", o && strstr(o, "`inline code`"));
    free(o);
  }
  doc_free(d);
}
static void list_code(void)
{
  Doc *d = md_file("/tmp/quill_md_list.md", "1. First step\n\n   ```\n   make all\n   ```\n\n   Then this.\n\n2. Second step\n3. Third\n\nAfter.\n");
  u32 i, c = 0, then = 0, second = 0;
  const ListLevel *lv;
  if (!d) { ok("md list code: read", 0); return; }
  for (i = 0; i < d->np; i++) {
    if (!strcmp(d->p[i]->t, "make all")) c = i;
    if (!strcmp(d->p[i]->t, "Then this.")) then = i;
    if (!strcmp(d->p[i]->t, "Second step")) second = i;
  }
  lv = d->p[0]->pf.list ? &d->lists[d->p[0]->pf.list - 1].lvl[0] : NULL;
  ok("md list code: found", c && then && second && lv);
  if (!lv) { doc_free(d); return; }
  ok("md list code: the block at the item's text indent, no number", fmt_is_code_style(d, d->p[c]->pf.style) && !d->p[c]->pf.list && d->p[c]->pf.left == lv->left);
  ok("md list code: the paragraph after it in the item, no number", !d->p[then]->pf.list && d->p[then]->pf.left == lv->left && d->p[then]->pf.first == 0);
  ok("md list code: the list goes on", d->p[second]->pf.list == d->p[0]->pf.list && d->p[i - 1]->pf.list == 0);
  {
    char *o = md_out(d, "/tmp/quill_md_list2.md");
    Doc *e = o ? md_file("/tmp/quill_md_list3.md", o) : NULL;
    u32 j, c2 = 0;
    ok("md list code: written inside the item", o && strstr(o, "1. First step\n\n   ```\n   make all\n   ```\n\n   Then this.\n\n2. Second step"));
    if (e) for (j = 0; j < e->np; j++) if (!strcmp(e->p[j]->t, "make all")) c2 = j;
    ok("md list code: round trip", e && c2 && e->p[c2]->pf.left == lv->left && !e->p[c2]->pf.list);
    doc_free(e); free(o);
  }
  /* a fence straight under the item's line */
  d = (doc_free(d), md_file("/tmp/quill_md_list4.md", "- Item\n  ```\n  code\n  ```\n- Next\n"));
  if (d) {
    for (i = 0; i < d->np && strcmp(d->p[i]->t, "code"); i++) {}
    ok("md list code: a fence right under the item", i < d->np && fmt_is_code_style(d, d->p[i]->pf.style) && d->p[i]->pf.left > 0 && i + 1 < d->np && d->p[i + 1]->pf.list);
  }
  doc_free(d);
}
static void pictures(void)
{
  size_t n;
  u8 *png = file_read("tests/data/disc.png", &n);
  Doc *d;
  u32 i;
  int capk;
  char *o;
  if (!png || !file_write("/tmp/quill_md_pic.png", png, n)) { ok("md pictures: test picture", 0); free(png); return; }
  d = md_file("/tmp/quill_md_pic.md", "Text.\n\n![A disc on its own](quill_md_pic.png)\n\nA line with ![inline](quill_md_pic.png) in it.\n");
  free(png);
  if (!d) { ok("md pictures: read", 0); return; }
  capk = doc_style(d, "Caption");
  for (i = 0; i < d->np && !(d->p[i]->len == 4 && IS_PIC(d->p[i]->t)); i++) {}
  ok("md picture alone: a caption with its alt text under it", i + 1 < d->np && capk >= 0 && d->p[i + 1]->pf.style == capk && !strcmp(d->p[i + 1]->t, "A disc on its own"));
  ok("md picture in a line: no caption", i + 2 < d->np && d->p[i + 2]->pf.style != capk && !strncmp(d->p[i + 2]->t, "A line with ", 12));
  ok("md pictures: where they came from kept", d->nimages >= 1 && !strcmp(d->images[0].src, "quill_md_pic.png"));
  o = md_out(d, "/tmp/quill_md_pic2.md");
  ok("md pictures: written by their file's name", o && strstr(o, "![A disc on its own](quill_md_pic.png)") && strstr(o, "![inline](quill_md_pic.png)") && !strstr(o, "data:image"));
  ok("md pictures: the caption not written twice", o && !strstr(o, "\nA disc on its own\n"));
  free(o);
  /* a picture changed, or one from nowhere: a data: URI */
  if (d->nimages) {
    d->images[0].src[0] = 0;
    o = md_out(d, "/tmp/quill_md_pic3.md");
    ok("md pictures: from nowhere: a data: URI", o && strstr(o, "](data:image/png;base64,"));
    free(o);
  }
  doc_free(d);
}

/* (0.16-test4 report, issue 12) a list item's number or bullet in the paragraph mark's formatting (its
   style, the mark's own properties, the level's font), never its first run's: items starting with inline code */
static void list_markers(void)
{
  Doc *d = md_file("/tmp/quill_md_mark.md", "1. `Riptide STATUS`: is the card up?\n2. `ping` your router.\n\n- `PAGE=Names` opens on that page.\n- Plain item.\n");
  Layout *L;
  CharFmt lf, sf;
  u32 i, n = 0;
  int good = 1, wsame = 1;
  i32 w0 = -1;
  if (!d) { ok("md list markers: read", 0); return; }
  L = lay_new(d, &fs);
  lay_update(L);
  for (i = 0; i < d->np; i++) {
    const Para *p = d->p[i];
    if (!p->pf.list) continue;
    n++;
    lay_label_fmt(d, p, &lf);
    sf = d->styles[p->pf.style].cf;
    /* the first run is code (another font, smaller); the label isn't */
    if (lf.font != sf.font || lf.size != sf.size || (p->r[0].f.font == lf.font && p->r[0].f.size == lf.size && p->nr > 1)) good = 0;
    if (i < L->npl && L->pl[i].label[0] && !strcmp(L->pl[i].label, "\xE2\x80\xA2")) { if (w0 < 0) w0 = L->pl[i].labelw; else if (L->pl[i].labelw != w0) wsame = 0; }
  }
  ok("md list markers: numbers and bullets in the paragraph's style, not the code run's", n == 4 && good);
  ok("md list markers: a bullet before code as wide as one before plain text", w0 > 0 && wsame);
  /* the mark's own run properties and the level's font win over the style */
  {
    Para *p = d->p[0];
    static const char mk[] = "<w:b/><w:sz w:val=\"32\"/><w:color w:val=\"FF0000\"/>";
    u16 old = p->pf.mrx;
    int k = doc_font(d, "Arial");
    p->pf.mrx = rx_add(mk, strlen(mk));
    lay_label_fmt(d, p, &lf);
    ok("md list markers: the paragraph mark's bold, size and colour", (lf.flags & CF_BOLD) && lf.size == 32 && lf.color == 0xFF0000);
    p->pf.mrx = old;
    strcpy(d->lists[p->pf.list - 1].lvl[p->pf.level].font, "Arial");
    lay_label_fmt(d, p, &lf);
    ok("md list markers: the level's font", lf.font == k);
    strcpy(d->lists[p->pf.list - 1].lvl[p->pf.level].font, "Symbol");
    lay_label_fmt(d, p, &lf);
    ok("md list markers: not a Symbol level font", lf.font == d->styles[p->pf.style].cf.font);
    d->lists[p->pf.list - 1].lvl[p->pf.level].font[0] = 0;
  }
  /* .docx written as before: no run properties made up for the marks */
  {
    size_t m;
    char *x;
    Doc *e;
    char err[200];
    unsigned lost = 0;
    ok("md list markers: saved", doc_save_file(d, "/tmp/quill_md_mark.docx"));
    x = (char *)file_read("/tmp/quill_md_mark.docx", &m);
    e = doc_load_file("/tmp/quill_md_mark.docx", &lost, err, sizeof err);
    ok("md list markers: .docx round trip keeps the code runs and no mark formatting", x && e && e->np == d->np && e->p[0]->nr == d->p[0]->nr &&
       e->p[0]->r[0].f.font == d->p[0]->r[0].f.font && e->p[0]->r[0].f.size == d->p[0]->r[0].f.size && !e->p[0]->pf.mrx);
    free(x); doc_free(e);
  }
  lay_free(L);
  doc_free(d);
}
/* (0.16-test4 report, issue 15) Markdown's tables take the whole text width whatever the paper; full-width
   tables follow a change of paper; tblW pct read and written */
static i32 grid_sum(const Table *t) { i32 s = 0; int k; for (k = 0; k < t->ncols; k++) s += t->grid[k]; return s; }
static void table_width(void)
{
  Doc *d = md_file("/tmp/quill_md_tbl.md", "| a | b | c |\n|---|---|---|\n| 1 | 2 | 3 |\n");
  Layout *L;
  Table *t;
  i32 w;
  if (!d || !d->ntables) { ok("md table width: read", 0); doc_free(d); return; }
  t = &d->tables[0];
  ok("md table width: the whole text width", t->pctw == 5000);
  d->page.width = 12240; d->page.height = 15840;          /* Letter */
  L = lay_new(d, &fs); lay_update(L);
  w = d->page.width - d->page.left - d->page.right;
  ok("md table width: Letter's text width", grid_sum(t) == w);
  d->page.width = 11906; d->page.height = 16838; d->ver++;   /* A4, as PAPER0 does */
  lay_free(L); L = lay_new(d, &fs); lay_update(L);
  w = d->page.width - d->page.left - d->page.right;
  ok("md table width: A4's, not past the margin", grid_sum(t) == w && t->grid[0] + t->grid[1] + t->grid[2] == 9026);
  {
    size_t m;
    char *x;
    Doc *e;
    char err[200];
    unsigned lost = 0;
    ok("md table width: saved", doc_save_file(d, "/tmp/quill_md_tbl.docx"));
    x = (char *)file_read("/tmp/quill_md_tbl.docx", &m);
    e = doc_load_file("/tmp/quill_md_tbl.docx", &lost, err, sizeof err);
    ok("md table width: tblW pct read back", e && e->ntables && e->tables[0].pctw == 5000);
    free(x); doc_free(e);
  }
  lay_free(L);
  doc_free(d);
  /* a table made full width in the document follows the paper; a narrower one doesn't */
  d = doc_new();
  {
    Pos at = doc_start(d);
    i32 w0 = d->page.width - d->page.left - d->page.right, w1;
    int n;
    ok("tables follow: two tables", tbl_insert(d, &at, 2, 3, w0) && d->ntables == 1);
    at = doc_end_pos(d);
    ok("tables follow: a narrow one", tbl_insert(d, &at, 2, 2, 3000) && d->ntables == 2);
    d->tables[0].autofit = d->tables[1].autofit = 1;
    d->page.width = 12240;
    w1 = d->page.width - d->page.left - d->page.right;
    n = doc_tables_follow(d, w0, w1);
    ok("tables follow: the full-width one widened, the other kept", n == 1 && grid_sum(&d->tables[0]) == w1 && grid_sum(&d->tables[1]) == 3000);
  }
  doc_free(d);
}
void test_wp_mdfix(void)
{
  table_width();
  list_markers();
  front_matter();
  code_blocks();
  list_code();
  pictures();
}
