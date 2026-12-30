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

void test_wp_parity(void)
{
  spelling_options();
  remove_personal();
}
