/*
 * latex.c - LaTeX files (.tex, .latex, .ltx), read and written (the parity work of 2026-12-30;
 * WordCraft reads and writes them through its craft-latex crate, docs/wordcraft-gap.md section 2).
 *
 * Writing, as WordCraft's export does: a comment saying who wrote it, \documentclass{article} with
 * the packages used, hyperref's pdftitle and pdfauthor from the properties, then the body: headings
 * 1-5 as \section* ... \subparagraph* (the Title style as a centred \LARGE line), paragraphs, bold,
 * italic, underline, strikethrough (ulem's \sout), super- and subscript, monospaced text as
 * \texttt, links as \href, lists as itemize and enumerate (nested by level), the Quote style as
 * quote, tables as tabular in a center environment (merged cells as \multicolumn), footnotes and
 * endnotes as \footnote, page breaks as \newpage, equations as $...$ or \[...\] through the
 * equation editor's LaTeX (core/mathedit.c math_to_latex), pictures as their alternative text
 * (\textit{[Picture: ...]}); text escaped for TeX.
 *
 * Reading: a document's body (between \begin{document} and \end{document}, or the whole file if
 * there is none) turned into Markdown and read by core/markdown.c: \section ... \subparagraph
 * (starred or not), \title/\author (the properties; \maketitle shows the title), paragraphs (blank
 * lines), \textbf, \textit, \emph, \underline, \sout, \texttt, \textsuperscript, \textsubscript,
 * \href, \url, itemize, enumerate and description, quote and quotation, tabular (& and \\; \hline
 * and the column specification dropped), \footnote, \newpage, \\ line breaks, ~ and the usual
 * escapes and ligatures (-- --- `` ''); $...$, \(...\), \[...\], equation and align environments
 * become equations (math_from_latex). Commands Quill doesn't know leave their arguments' text.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "docx.h"
#include "fmtio.h"
#include "math.h"
#include "mathedit.h"

/* ================================================================== */
/* writing */
static void tex_esc(Buf *b, const char *s, u32 n)
{
  u32 i;
  for (i = 0; i < n; i++) {
    char c = s[i];
    switch (c) {
    case '\\': buf_adds(b, "\\textbackslash{}"); break;
    case '{': case '}': case '$': case '&': case '#': case '_': case '%': buf_addc(b, '\\'); buf_addc(b, c); break;
    case '~': buf_adds(b, "\\textasciitilde{}"); break;
    case '^': buf_adds(b, "\\textasciicircum{}"); break;
    case '\v': buf_adds(b, "\\\\\n"); break;
    case '\t': buf_adds(b, "\\quad "); break;
    default:
      if ((u8)c == 0xC2 && i + 1 < n && (u8)s[i + 1] == 0xA0) { buf_addc(b, '~'); i++; }   /* (a no-break space) */
      else buf_addc(b, c);
    }
  }
}
typedef struct { Doc *d; Buf *b; } TW;
static void tex_runs(TW *w, const Para *p, int innote);
/* a note's text, its paragraphs joined */
static void tex_note(TW *w, const Story *s)
{
  u32 j;
  buf_adds(w->b, "\\footnote{");
  for (j = 0; j < s->np; j++) { if (j) buf_adds(w->b, " \\par "); tex_runs(w, s->p[j], 1); }
  buf_addc(w->b, '}');
}
static void tex_runs(TW *w, const Para *p, int innote)
{
  Doc *d = w->d;
  Buf *b = w->b;
  const CharFmt *base = &d->styles[p->pf.style < d->nstyles ? p->pf.style : 0].cf;
  u32 k, start = 0;
  for (k = 0; k < p->nr; k++) {
    const CharFmt *f = &p->r[k].f;
    u32 end = p->r[k].end, i = start;
    int closes = 0;
    if (end == start || f->rev == REV_DEL) { start = end; continue; }
    if (f->link) { const char *u = doc_link_url(d, f->link); buf_adds(b, "\\href{"); for (; *u; u++) { if (*u == '%' || *u == '#' || *u == '\\') buf_addc(b, '\\'); buf_addc(b, *u); } buf_adds(b, "}{"); closes++; }
    if ((f->flags & CF_BOLD) && !(base->flags & CF_BOLD)) { buf_adds(b, "\\textbf{"); closes++; }
    if ((f->flags & CF_ITALIC) && !(base->flags & CF_ITALIC)) { buf_adds(b, "\\textit{"); closes++; }
    if ((f->flags & CF_UNDERLINE) && !f->link && !(base->flags & CF_UNDERLINE)) { buf_adds(b, "\\underline{"); closes++; }
    if (f->flags & CF_STRIKE) { buf_adds(b, "\\sout{"); closes++; }
    if (f->flags & CF_SUPER) { buf_adds(b, "\\textsuperscript{"); closes++; }
    if (f->flags & CF_SUB) { buf_adds(b, "\\textsubscript{"); closes++; }
    if (fmt_mono_font(d->fonts[f->font]) && !fmt_mono_font(d->fonts[base->font])) { buf_adds(b, "\\texttt{"); closes++; }
    while (i < end) {
      u32 j;
      for (j = i; j < end; j++) {
        u8 c = (u8)p->t[j];
        if ((c == 0xF3 || c == 0xF4) && j + 4 <= end) break;
        if (c == 0xEE && j + 3 <= end && IS_FIELD(p->t + j)) break;
      }
      if (j > i) tex_esc(b, p->t + i, j - i);
      i = j;
      if (i >= end) break;
      if (IS_FIELD(p->t + i)) { i += 3; continue; }
      if (IS_MATH(p->t + i)) {
        const MathEq *e = doc_math(d, math_index(p->t + i));
        if (e) { buf_adds(b, e->display ? "\\[" : "$"); math_to_latex(e, b); buf_adds(b, e->display ? "\\]" : "$"); }
        i += 4;
        continue;
      }
      if (IS_PIC(p->t + i)) {
        int n = pic_index(p->t + i);
        const Image *im = n >= 0 && n < d->nimages ? &d->images[n] : NULL;
        if (im && im->kind == OBJ_PICTURE) {
          buf_adds(b, "\\textit{[Picture: ");
          tex_esc(b, im->alt[0] ? im->alt : im->title, (u32)strlen(im->alt[0] ? im->alt : im->title));
          buf_adds(b, "]}");
        }
        i += 4;
        continue;
      }
      if ((IS_NOTE(p->t + i) || IS_ENOTE(p->t + i)) && !innote) {
        int en = IS_ENOTE(p->t + i), n = note_index(p->t + i);
        if (n >= 0 && n < (en ? d->nenotes : d->nnotes)) tex_note(w, en ? &d->enotes[n] : &d->notes[n]);
      }
      i += 4;
    }
    while (closes-- > 0) buf_addc(b, '}');
    start = end;
  }
}
static int tex_table(TW *w, Para **p, u32 i, u32 end);
static void tex_blocks(TW *w, Para **p, u32 a, u32 b)
{
  Doc *d = w->d;
  Buf *o = w->b;
  u32 i = a;
  static const char *const secs[6] = { "", "section", "subsection", "subsubsection", "paragraph", "subparagraph" };
  while (i < b) {
    const Para *q = p[i];
    int k = q->pf.style < d->nstyles ? q->pf.style : 0, h;
    if (top_cell(&q->pf)->table) { i = (u32)tex_table(w, p, i, b); continue; }
    if (q->pf.pagebreak && i > a) buf_adds(o, "\\newpage\n\n");
    if (q->pf.list && q->pf.list <= d->nlists) {
      /* a list: environments opened and closed with the levels */
      u16 list = q->pf.list;
      int open[9], depth = -1, z;
      while (i < b && p[i]->pf.list == list && !top_cell(&p[i]->pf)->table) {
        const Para *r = p[i];
        int lvl = r->pf.level > 8 ? 8 : r->pf.level;
        if (lvl > depth + 1) lvl = depth + 1;
        while (depth > lvl) { buf_adds(o, open[depth] ? "\\end{enumerate}\n" : "\\end{itemize}\n"); depth--; }
        if (depth < lvl) {
          int num = d->lists[list - 1].lvl[lvl].fmt != NF_BULLET && d->lists[list - 1].lvl[lvl].fmt != NF_NONE;
          depth = lvl; open[depth] = num;
          buf_adds(o, num ? "\\begin{enumerate}\n" : "\\begin{itemize}\n");
        }
        buf_adds(o, "\\item ");
        tex_runs(w, r, 0);
        buf_addc(o, '\n');
        i++;
      }
      for (z = depth; z >= 0; z--) buf_adds(o, open[z] ? "\\end{enumerate}\n" : "\\end{itemize}\n");
      buf_addc(o, '\n');
      continue;
    }
    h = fmt_heading_level(d, k);
    if (!strcmp(d->styles[k].id, "Title")) { buf_adds(o, "\\begin{center}\n{\\LARGE "); tex_runs(w, q, 0); buf_adds(o, "}\n\\end{center}\n\n"); i++; continue; }
    if (h) {
      buf_printf(o, "\\%s*{", secs[h > 5 ? 5 : h]);
      tex_runs(w, q, 0);
      buf_adds(o, "}\n\n");
      i++;
      continue;
    }
    if (!strcmp(d->styles[k].id, "Quote") || !strcmp(d->styles[k].name, "Quote") || !strcmp(d->styles[k].name, "Intense Quote")) {
      buf_adds(o, "\\begin{quote}\n");
      tex_runs(w, q, 0);
      buf_adds(o, "\n\\end{quote}\n\n");
      i++;
      continue;
    }
    if (q->pf.align == AL_CENTER) { buf_adds(o, "\\begin{center}\n"); tex_runs(w, q, 0); buf_adds(o, "\n\\end{center}\n\n"); i++; continue; }
    if (!q->len) { i++; continue; }
    tex_runs(w, q, 0);
    buf_adds(o, "\n\n");
    i++;
  }
}
static int tex_table(TW *w, Para **p, u32 i, u32 end)
{
  Doc *d = w->d;
  Buf *o = w->b;
  u16 tn = top_cell(&p[i]->pf)->table;
  const Table *t = tn <= d->ntables ? &d->tables[tn - 1] : NULL;
  int ncols = t ? t->ncols : 1, c, row;
  u32 j = i;
  buf_adds(o, "\\begin{center}\n\\begin{tabular}{|");
  for (c = 0; c < ncols; c++) buf_adds(o, "l|");
  buf_adds(o, "}\n\\hline\n");
  while (j < end && top_cell(&p[j]->pf)->table == tn) {
    int col = 0;
    row = top_cell(&p[j]->pf)->row;
    while (j < end && top_cell(&p[j]->pf)->table == tn && top_cell(&p[j]->pf)->row == row) {
      const Cell *y = top_cell(&p[j]->pf);
      int sp = y->span ? y->span : 1, firstp = 1;
      while (col < y->col) { if (col) buf_adds(o, " & "); col++; }      /* (empty cells before it) */
      if (col) buf_adds(o, " & ");
      if (sp > 1) buf_printf(o, "\\multicolumn{%d}{|l|}{", sp);
      while (j < end && top_cell(&p[j]->pf)->table == tn && top_cell(&p[j]->pf)->row == row && top_cell(&p[j]->pf)->col == y->col) {
        if (y->vmerge != VM_CONT) { if (!firstp) buf_adds(o, " \\newline "); tex_runs(w, p[j], 0); }
        firstp = 0;
        j++;
      }
      if (sp > 1) buf_addc(o, '}');
      col += sp;
    }
    while (col < ncols) { buf_adds(o, " & "); col++; }
    buf_adds(o, " \\\\\n\\hline\n");
  }
  buf_adds(o, "\\end{tabular}\n\\end{center}\n\n");
  return (int)j;
}
static u8 *tex_save(Doc *d, size_t *len)
{
  Buf b;
  TW w;
  buf_init(&b);
  w.d = d; w.b = &b;
  buf_adds(&b, "% Written by Quill\n\\documentclass{article}\n\\usepackage[utf8]{inputenc}\n\\usepackage[T1]{fontenc}\n"
               "\\usepackage{amsmath}\n\\usepackage[normalem]{ulem}\n\\usepackage{hyperref}\n");
  if (d->title[0] || d->author[0]) {
    buf_adds(&b, "\\hypersetup{");
    if (d->title[0]) { buf_adds(&b, "pdftitle={"); tex_esc(&b, d->title, (u32)strlen(d->title)); buf_addc(&b, '}'); }
    if (d->title[0] && d->author[0]) buf_adds(&b, ", ");
    if (d->author[0]) { buf_adds(&b, "pdfauthor={"); tex_esc(&b, d->author, (u32)strlen(d->author)); buf_addc(&b, '}'); }
    buf_adds(&b, "}\n");
  }
  buf_adds(&b, "\\begin{document}\n\n");
  tex_blocks(&w, d->p, 0, d->np);
  buf_adds(&b, "\\end{document}\n");
  if (b.oom) { buf_free(&b); return NULL; }
  *len = b.len;
  return (u8 *)buf_take(&b);
}

/* ================================================================== */
/* reading: LaTeX to Markdown, then core/markdown.c's reader */
typedef struct {
  const char *s; size_t n, i;
  Buf md;
  char **maths; int nmaths; u8 *disp;       /* the equations' LaTeX, put back after reading */
  int list[16], depth;                       /* list kinds open: 0 itemize, 1 enumerate, 2 description */
  int intable, cellstart;
  struct { const char *s; size_t n; } notes[256]; int nnotes;   /* footnotes' text, written after the body */
  char title[256], author[256];
  int oom;
} TR;
#define MATHTAG "QXMATHQ"                     /* (a placeholder no text has: "QXMATHQ<n>Z") */
static int t_letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
/* the {argument} at r->i (after spaces), its text's start and length; 0 if none */
static int t_arg(TR *r, size_t *a, size_t *len)
{
  size_t i = r->i;
  int depth = 0;
  while (i < r->n && (r->s[i] == ' ' || r->s[i] == '\n' || r->s[i] == '\t')) i++;
  if (i < r->n && r->s[i] == '[') {                 /* an optional argument: passed over */
    while (i < r->n && r->s[i] != ']') i++;
    if (i < r->n) i++;
    while (i < r->n && (r->s[i] == ' ' || r->s[i] == '\n')) i++;
  }
  if (i >= r->n || r->s[i] != '{') return 0;
  *a = i + 1;
  for (; i < r->n; i++) {
    if (r->s[i] == '\\' && i + 1 < r->n) { i++; continue; }
    if (r->s[i] == '{') depth++;
    else if (r->s[i] == '}' && --depth == 0) { *len = i - *a; r->i = i + 1; return 1; }
  }
  *len = r->n - *a; r->i = r->n;
  return 1;
}
static void t_text(TR *r, const char *s, size_t n);
/* Markdown's punctuation escaped */
static void md_lit(TR *r, char c)
{
  if (strchr("\\`*_[]<>#|~!", c) || (c == '-' && r->md.len && r->md.data[r->md.len - 1] == '\n') || (c == '+' && r->md.len && r->md.data[r->md.len - 1] == '\n')) buf_addc(&r->md, '\\');
  buf_addc(&r->md, c);
}
static void t_math(TR *r, const char *s, size_t n, int display)
{
  char **nm;
  u8 *nd;
  char *m;
  if (!(nm = (char **)realloc(r->maths, (size_t)(r->nmaths + 1) * sizeof *nm))) { r->oom = 1; return; }
  r->maths = nm;
  if (!(nd = (u8 *)realloc(r->disp, (size_t)(r->nmaths + 1)))) { r->oom = 1; return; }
  r->disp = nd;
  if (!(m = (char *)malloc(n + 1))) { r->oom = 1; return; }
  memcpy(m, s, n); m[n] = 0;
  r->maths[r->nmaths] = m; r->disp[r->nmaths] = (u8)display;
  if (display) buf_adds(&r->md, "\n\n");
  buf_printf(&r->md, MATHTAG "%dZ", r->nmaths++);
  if (display) buf_adds(&r->md, "\n\n");
}
/* a command's argument as text wrapped in Markdown marks */
static void t_wrap(TR *r, const char *open, const char *close)
{
  size_t a, n;
  if (!t_arg(r, &a, &n)) return;
  buf_adds(&r->md, open);
  t_text(r, r->s + a, n);
  buf_adds(&r->md, close);
}
static void t_end_par(TR *r) { if (!r->intable) buf_adds(&r->md, "\n\n"); }
static void t_command(TR *r)
{
  char name[32];
  size_t k = 0, a, n;
  r->i++;                                     /* past the backslash */
  if (r->i >= r->n) return;
  if (!t_letter(r->s[r->i])) {
    char c = r->s[r->i++];
    if (c == '\\') { if (r->intable) { buf_adds(&r->md, " |\n|"); r->cellstart = 1; } else buf_adds(&r->md, "\\\n"); }
    else if (c == '[') {                       /* \[ ... \] */
      const char *e = strstr(r->s + r->i, "\\]");
      size_t len = e && (size_t)(e - r->s) <= r->n ? (size_t)(e - (r->s + r->i)) : r->n - r->i;
      t_math(r, r->s + r->i, len, 1); r->i += len + (e ? 2 : 0);
    } else if (c == '(') {
      const char *e = strstr(r->s + r->i, "\\)");
      size_t len = e && (size_t)(e - r->s) <= r->n ? (size_t)(e - (r->s + r->i)) : r->n - r->i;
      t_math(r, r->s + r->i, len, 0); r->i += len + (e ? 2 : 0);
    } else if (c == ',' || c == ';' || c == ' ') buf_addc(&r->md, ' ');
    else if (c != '-' && c != '/') md_lit(r, c);           /* \& \% \$ \# \_ \{ \} */
    return;
  }
  while (r->i < r->n && t_letter(r->s[r->i]) && k < sizeof name - 1) name[k++] = r->s[r->i++];
  name[k] = 0;
  while (r->i < r->n && t_letter(r->s[r->i])) r->i++;
  if (r->i < r->n && r->s[r->i] == '*') r->i++;
  {
    static const char *const secs[] = { "part", "chapter", "section", "subsection", "subsubsection", "paragraph", "subparagraph" };
    static const int levels[] = { 1, 1, 1, 2, 3, 4, 5 };
    size_t s;
    for (s = 0; s < sizeof secs / sizeof secs[0]; s++) if (!strcmp(name, secs[s])) {
      int z;
      t_end_par(r);
      for (z = 0; z < levels[s]; z++) buf_addc(&r->md, '#');
      buf_addc(&r->md, ' ');
      if (t_arg(r, &a, &n)) t_text(r, r->s + a, n);
      t_end_par(r);
      return;
    }
  }
  if (!strcmp(name, "textbf") || !strcmp(name, "bf")) { t_wrap(r, "**", "**"); return; }
  if (!strcmp(name, "textit") || !strcmp(name, "emph") || !strcmp(name, "textsl")) { t_wrap(r, "*", "*"); return; }
  if (!strcmp(name, "underline") || !strcmp(name, "uline")) { t_wrap(r, "<u>", "</u>"); return; }
  if (!strcmp(name, "sout") || !strcmp(name, "st")) { t_wrap(r, "~~", "~~"); return; }
  if (!strcmp(name, "textsuperscript")) { t_wrap(r, "<sup>", "</sup>"); return; }
  if (!strcmp(name, "textsubscript")) { t_wrap(r, "<sub>", "</sub>"); return; }
  if (!strcmp(name, "texttt") || !strcmp(name, "verb")) {
    if (t_arg(r, &a, &n)) { buf_addc(&r->md, '`'); buf_add(&r->md, r->s + a, n); buf_addc(&r->md, '`'); }
    return;
  }
  if (!strcmp(name, "href")) {
    size_t ua, un;
    if (t_arg(r, &ua, &un) && t_arg(r, &a, &n)) {
      size_t z;
      buf_addc(&r->md, '[');
      t_text(r, r->s + a, n);
      buf_adds(&r->md, "](<");
      for (z = ua; z < ua + un; z++) if (r->s[z] != '\\') buf_addc(&r->md, r->s[z]);
      buf_adds(&r->md, ">)");
    }
    return;
  }
  if (!strcmp(name, "url")) { if (t_arg(r, &a, &n)) { buf_addc(&r->md, '<'); buf_add(&r->md, r->s + a, n); buf_addc(&r->md, '>'); } return; }
  if (!strcmp(name, "footnote")) {
    /* Markdown's [^n], its text written after the body */
    if (t_arg(r, &a, &n) && r->nnotes < 256) {
      r->notes[r->nnotes].s = r->s + a; r->notes[r->nnotes].n = n;
      buf_printf(&r->md, "[^%d]", ++r->nnotes);
    }
    return;
  }
  if (!strcmp(name, "title") || !strcmp(name, "author")) {
    if (t_arg(r, &a, &n)) {
      char *dst = name[0] == 't' ? r->title : r->author;
      size_t z, o = 0;
      for (z = a; z < a + n && o < 255; z++) if (r->s[z] != '\\' && r->s[z] != '{' && r->s[z] != '}') dst[o++] = r->s[z];
      dst[o] = 0;
    }
    return;
  }
  if (!strcmp(name, "maketitle")) { if (r->title[0]) { t_end_par(r); buf_adds(&r->md, "QXTITLEQ"); t_text(r, r->title, strlen(r->title)); t_end_par(r); } return; }
  if (!strcmp(name, "newpage") || !strcmp(name, "clearpage") || !strcmp(name, "pagebreak")) { t_end_par(r); buf_adds(&r->md, "QXPAGEQ"); return; }
  if (!strcmp(name, "par")) { t_end_par(r); return; }
  if (!strcmp(name, "newline") || !strcmp(name, "linebreak")) { buf_adds(&r->md, r->intable ? "<br>" : "\\\n"); return; }
  if (!strcmp(name, "item")) {
    int d = r->depth > 0 ? r->depth - 1 : 0, z, ind = 0;
    for (z = 0; z < d && z < 16; z++) ind += r->list[z] == 1 ? 3 : 2;     /* (CommonMark: under the parent's text) */
    if (r->i < r->n && r->s[r->i] == '[') {              /* description's \item[term] */
      size_t e = r->i;
      while (e < r->n && r->s[e] != ']') e++;
      buf_adds(&r->md, "\n");
      for (z = 0; z < ind; z++) buf_addc(&r->md, ' ');
      buf_adds(&r->md, "- **");
      t_text(r, r->s + r->i + 1, e - r->i - 1);
      buf_adds(&r->md, "** ");
      r->i = e < r->n ? e + 1 : e;
      return;
    }
    buf_addc(&r->md, '\n');
    for (z = 0; z < ind; z++) buf_addc(&r->md, ' ');
    buf_adds(&r->md, r->depth > 0 && r->list[r->depth - 1] == 1 ? "1. " : "- ");
    while (r->i < r->n && r->s[r->i] == ' ') r->i++;
    return;
  }
  if (!strcmp(name, "begin") || !strcmp(name, "end")) {
    int begin = name[0] == 'b';
    char env[32];
    size_t z;
    if (!t_arg(r, &a, &n)) return;
    for (z = 0; z < n && z < sizeof env - 1; z++) env[z] = r->s[a + z];
    env[z] = 0;
    if (z && env[z - 1] == '*') env[z - 1] = 0;
    if (!strcmp(env, "document")) return;
    if (!strcmp(env, "itemize") || !strcmp(env, "enumerate") || !strcmp(env, "description")) {
      if (begin) { if (!r->depth) t_end_par(r); if (r->depth < 16) r->list[r->depth] = env[0] == 'e' ? 1 : env[0] == 'd' ? 2 : 0; r->depth++; }
      else { if (r->depth) r->depth--; if (!r->depth) t_end_par(r); }
      return;
    }
    if (!strcmp(env, "quote") || !strcmp(env, "quotation")) { t_end_par(r); if (begin) buf_adds(&r->md, "> "); return; }
    if (!strcmp(env, "center") || !strcmp(env, "flushleft") || !strcmp(env, "flushright")) { t_end_par(r); return; }
    if (!strcmp(env, "tabular") || !strcmp(env, "tabularx") || !strcmp(env, "longtable")) {
      if (begin) {
        /* the column specification passed over; a heading-less table: Markdown wants one, so the first row is it */
        size_t ca, cn;
        int cols = 0;
        if (t_arg(r, &ca, &cn)) for (z = ca; z < ca + cn; z++) if (r->s[z] == 'l' || r->s[z] == 'c' || r->s[z] == 'r' || r->s[z] == 'p' || r->s[z] == 'X') cols++;
        t_end_par(r);
        buf_adds(&r->md, "|");
        r->intable = cols ? cols : 1; r->cellstart = 1;
      } else {
        /* the last row's |, and the heading's rule after the first */
        size_t m = r->md.len;
        while (m > 0 && (r->md.data[m - 1] == '|' || r->md.data[m - 1] == ' ' || r->md.data[m - 1] == '\n')) m--;
        r->md.len = m; r->md.data[m] = 0;
        buf_adds(&r->md, " |\n");
        r->intable = 0;
        t_end_par(r);
      }
      return;
    }
    if (!strcmp(env, "equation") || !strcmp(env, "align") || !strcmp(env, "displaymath") || !strcmp(env, "gather") || !strcmp(env, "multline")) {
      if (begin) {
        char endtag[48];
        const char *e;
        size_t len;
        snprintf(endtag, sizeof endtag, "\\end{%s", env);
        e = strstr(r->s + r->i, endtag);
        len = e && (size_t)(e - r->s) <= r->n ? (size_t)(e - (r->s + r->i)) : r->n - r->i;
        t_math(r, r->s + r->i, len, 1);
        r->i += len;
      }
      return;
    }
    return;                                   /* (figure, table, minipage...: their contents read on) */
  }
  if (!strcmp(name, "hline") || !strcmp(name, "toprule") || !strcmp(name, "midrule") || !strcmp(name, "bottomrule") || !strcmp(name, "cline") ||
      !strcmp(name, "label") || !strcmp(name, "documentclass") || !strcmp(name, "usepackage") || !strcmp(name, "hypersetup") ||
      !strcmp(name, "includegraphics") || !strcmp(name, "caption") || !strcmp(name, "vspace") || !strcmp(name, "hspace") || !strcmp(name, "ref") ||
      !strcmp(name, "cite") || !strcmp(name, "pagestyle") || !strcmp(name, "date") || !strcmp(name, "tableofcontents") || !strcmp(name, "setlength")) {
    while (t_arg(r, &a, &n)) if (!strcmp(name, "hline") || !strcmp(name, "label") || !strcmp(name, "tableofcontents")) break;
    if (!strcmp(name, "includegraphics")) buf_adds(&r->md, "*[Picture]*");
    return;
  }
  if (!strcmp(name, "multicolumn")) { size_t x; if (t_arg(r, &x, &n) && t_arg(r, &x, &n) && t_arg(r, &a, &n)) t_text(r, r->s + a, n); return; }
  if (!strcmp(name, "textbackslash")) { buf_adds(&r->md, "\\\\"); t_arg(r, &a, &n); return; }
  if (!strcmp(name, "textasciitilde")) { buf_adds(&r->md, "\\~"); t_arg(r, &a, &n); return; }
  if (!strcmp(name, "textasciicircum")) { buf_addc(&r->md, '^'); t_arg(r, &a, &n); return; }
  if (!strcmp(name, "ldots") || !strcmp(name, "dots")) { buf_adds(&r->md, "\xe2\x80\xa6"); return; }
  if (!strcmp(name, "LaTeX")) { buf_adds(&r->md, "LaTeX"); return; }
  if (!strcmp(name, "TeX")) { buf_adds(&r->md, "TeX"); return; }
  if (!strcmp(name, "quad") || !strcmp(name, "qquad")) { buf_adds(&r->md, "  "); return; }
  /* anything else: its arguments' text */
  while (t_arg(r, &a, &n)) t_text(r, r->s + a, n);
}
static void t_text(TR *r, const char *s, size_t n)
{
  TR sub = *r;
  size_t i;
  sub.s = s; sub.n = n; sub.i = 0;
  i = 0;
  while (sub.i < sub.n) {
    char c = sub.s[sub.i];
    (void)i;
    if (c == '%') { while (sub.i < sub.n && sub.s[sub.i] != '\n') sub.i++; if (sub.i < sub.n) sub.i++; continue; }
    if (c == '\\') { t_command(&sub); continue; }
    if (c == '$') {
      int display = sub.i + 1 < sub.n && sub.s[sub.i + 1] == '$';
      size_t a = sub.i + 1 + display, e = a;
      while (e < sub.n && !(sub.s[e] == '$' && sub.s[e - 1] != '\\')) e++;
      t_math(&sub, sub.s + a, e - a, display);
      sub.i = e + 1 + display;
      if (sub.i > sub.n) sub.i = sub.n;
      continue;
    }
    if (c == '{' || c == '}') { sub.i++; continue; }
    if (c == '~') { buf_adds(&sub.md, "\xc2\xa0"); sub.i++; continue; }
    if (c == '&' && sub.intable) { buf_adds(&sub.md, " |"); sub.i++; continue; }
    if (c == '-' && sub.i + 2 < sub.n && sub.s[sub.i + 1] == '-' && sub.s[sub.i + 2] == '-') { buf_adds(&sub.md, "\xe2\x80\x94"); sub.i += 3; continue; }
    if (c == '-' && sub.i + 1 < sub.n && sub.s[sub.i + 1] == '-') { buf_adds(&sub.md, "\xe2\x80\x93"); sub.i += 2; continue; }
    if (c == '`' && sub.i + 1 < sub.n && sub.s[sub.i + 1] == '`') { buf_adds(&sub.md, "\xe2\x80\x9c"); sub.i += 2; continue; }
    if (c == '\'' && sub.i + 1 < sub.n && sub.s[sub.i + 1] == '\'') { buf_adds(&sub.md, "\xe2\x80\x9d"); sub.i += 2; continue; }
    if (c == '\n') {
      /* a blank line ends a paragraph; a single newline is a space (in a list or a table too) */
      size_t e = sub.i + 1;
      while (e < sub.n && (sub.s[e] == ' ' || sub.s[e] == '\t')) e++;
      if (e < sub.n && sub.s[e] == '\n' && !sub.intable) { if (!sub.depth) t_end_par(&sub); while (e < sub.n && (sub.s[e] == '\n' || sub.s[e] == ' ' || sub.s[e] == '\t')) e++; sub.i = e; continue; }
      if (sub.md.len && sub.md.data[sub.md.len - 1] != '\n' && sub.md.data[sub.md.len - 1] != ' ') buf_addc(&sub.md, ' ');
      sub.i = e;
      continue;
    }
    if (sub.intable && sub.cellstart) { buf_addc(&sub.md, ' '); sub.cellstart = 0; }
    md_lit(&sub, c);
    sub.i++;
  }
  /* what the nested reading changed comes back (the source stays the caller's) */
  sub.s = r->s; sub.n = r->n; sub.i = r->i;
  *r = sub;
}
/* the Markdown table rows need the heading's rule after the first: put in when the table ends */
static void md_table_rules(Buf *md)
{
  /* each run of lines starting with '|' gets "| --- |..." after its first line */
  Buf o;
  size_t i = 0;
  int intab = 0;
  buf_init(&o);
  while (i < md->len) {
    size_t e = i;
    while (e < md->len && md->data[e] != '\n') e++;
    buf_add(&o, md->data + i, e - i);
    buf_addc(&o, '\n');
    if (md->data[i] == '|' && !intab) {
      int cols = 0;
      size_t z;
      for (z = i + 1; z < e; z++) if (md->data[z] == '|' && md->data[z - 1] != '\\') cols++;
      buf_addc(&o, '|');
      while (cols-- > 0) buf_adds(&o, " --- |");
      buf_addc(&o, '\n');
      intab = 1;
    } else if (md->data[i] != '|') intab = 0;
    i = e + 1;
  }
  buf_free(md);
  *md = o;
}
extern const DocFormat fmt_markdown;
/* every "QX...Q" marker in d replaced: an equation (its LaTeX read by the equation editor), the
   Title style, a page break */
static void put_back(Doc *d, TR *r)
{
  u32 i;
  int ts = doc_style(d, "Title");
  for (i = 0; i < d->np; i++) {
    Para *p = d->p[i];
    char *m;
    if (!strncmp(p->t, "QXTITLEQ", 8)) {
      Pos a = { 0, 0 }, b = { 0, 8 };
      a.para = b.para = i;
      doc_delete(d, a, b);
      if (ts >= 0) doc_apply_style(d, i, i, ts);
      p = d->p[i];
    }
    if (!strncmp(p->t, "QXPAGEQ", 7)) {
      Pos a = { 0, 0 }, b = { 0, 7 };
      ParaFmt pf;
      a.para = b.para = i;
      while (b.off < p->len && p->t[b.off] == ' ') b.off++;
      doc_delete(d, a, b);
      memset(&pf, 0, sizeof pf); pf.pagebreak = 1;
      if (i + 1 < d->np && !d->p[i]->len) doc_para_format(d, i + 1, i + 1, PM_BREAK, &pf);
      else doc_para_format(d, i, i, PM_BREAK, &pf);
      p = d->p[i];
    }
    while ((m = strstr(p->t, MATHTAG))) {
      Pos a, b;
      int k = atoi(m + strlen(MATHTAG));
      char *z = m + strlen(MATHTAG);
      MathEq *e;
      while (*z >= '0' && *z <= '9') z++;
      if (*z != 'Z' || k < 0 || k >= r->nmaths) break;
      a.para = b.para = i; a.off = (u32)(m - p->t); b.off = (u32)(z + 1 - p->t);
      doc_delete(d, a, b);
      e = math_from_latex(r->maths[k], r->disp[k]);
      if (e) doc_insert_math(d, &a, e, NULL);
      p = d->p[i];
    }
  }
}
static Doc *tex_load(const u8 *data, size_t len, unsigned *lost, char *err, size_t errcap)
{
  TR r;
  const char *s = (const char *)data, *b = NULL, *e = NULL;
  size_t n = len, k;
  Doc *d = NULL;
  memset(&r, 0, sizeof r);
  buf_init(&r.md);
  /* the preamble's \title and \author, then the body */
  for (k = 0; k + 16 <= n; k++) if (s[k] == '\\' && !strncmp(s + k, "\\begin{document}", 16)) { b = s + k + 16; break; }
  if (b) {
    TR pre = r;
    pre.s = s; pre.n = (size_t)(b - 16 - s); pre.i = 0;
    while (pre.i < pre.n) {
      if (pre.s[pre.i] == '%') { while (pre.i < pre.n && pre.s[pre.i] != '\n') pre.i++; continue; }
      if (pre.s[pre.i] == '\\' && (pre.i + 6 < pre.n) && (!strncmp(pre.s + pre.i, "\\title", 6) || !strncmp(pre.s + pre.i, "\\author", 7))) {
        Buf keep = pre.md;
        t_command(&pre);
        pre.md = keep;
        continue;
      }
      pre.i++;
    }
    memcpy(r.title, pre.title, sizeof r.title); memcpy(r.author, pre.author, sizeof r.author);
    r.md = pre.md;
    for (k = (size_t)(b - s); k + 14 <= n; k++) if (s[k] == '\\' && !strncmp(s + k, "\\end{document}", 14)) { e = s + k; break; }
    s = b; n = e ? (size_t)(e - b) : len - (size_t)(b - (const char *)data);
  }
  r.s = s; r.n = n; r.i = 0;
  t_text(&r, s, n);
  for (k = 0; k < (size_t)r.nnotes; k++) {
    buf_printf(&r.md, "\n\n[^%d]: ", (int)k + 1);
    t_text(&r, r.notes[k].s, r.notes[k].n);
  }
  md_table_rules(&r.md);
  if (!r.oom && !r.md.oom) d = fmt_markdown.load((const u8 *)(r.md.data ? r.md.data : ""), r.md.len, lost, err, errcap);
  if (d) {
    put_back(d, &r);
    if (r.title[0]) { strncpy(d->title, r.title, sizeof d->title - 1); d->title[sizeof d->title - 1] = 0; }
    if (r.author[0]) { strncpy(d->author, r.author, sizeof d->author - 1); d->author[sizeof d->author - 1] = 0; }
    doc_clear_undo(d);
    d->dirty = 0;
  } else if (!r.oom && err && errcap && !err[0]) snprintf(err, errcap, "The LaTeX file couldn't be read.");
  for (k = 0; k < (size_t)r.nmaths; k++) free(r.maths[k]);
  free(r.maths); free(r.disp);
  buf_free(&r.md);
  return d;
}
/* a LaTeX file: \documentclass, or a backslash command in its first kilobyte with \begin or \section */
static int tex_sniff(const u8 *data, size_t len)
{
  size_t n = len < 1024 ? len : 1024, i;
  for (i = 0; i + 14 <= n; i++) if (data[i] == '\\' && !memcmp(data + i, "\\documentclass", 14)) return 1;
  return 0;
}
const DocFormat fmt_latex = { "LaTeX", "tex|latex|ltx", tex_sniff, tex_load, tex_save, 0 };
