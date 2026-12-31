/*
 * Quill - (testing) the system's free memory lists checked, to find what spoils them: with the
 * start argument MEMCHECK=1 and DEBUG=, each startup step and each command walks every MemHeader's
 * chunks under Forbid and logs the first that is out of its header, misaligned, overlapping the
 * next or adding up to other than mh_Free. A spoilt list makes every later AllocMem slow or wrong
 * for every program, so the first step after which it shows is where to look.
 */
#include <stdio.h>
#include <exec/execbase.h>
#include <exec/memory.h>
#include <proto/exec.h>
#include "memcheck.h"

extern FILE *qlog;
extern struct ExecBase *SysBase;
int memcheck_on;
static int reported;

void memcheck(const char *where)
{
  struct Node *n;
  char bad[160];
  if (!memcheck_on || !qlog || reported) return;
  bad[0] = 0;
  Forbid();
  for (n = SysBase->MemList.lh_Head; n->ln_Succ && !bad[0]; n = n->ln_Succ) {
    struct MemHeader *mh = (struct MemHeader *)n;
    struct MemChunk *c, *prev = NULL;
    ULONG sum = 0, count = 0;
    for (c = mh->mh_First; c && !bad[0]; prev = c, c = c->mc_Next) {
      ULONG a = (ULONG)c, s = c->mc_Bytes;
      if (a < (ULONG)mh->mh_Lower || a >= (ULONG)mh->mh_Upper || (a & 7))
        sprintf(bad, "chunk %08lx out of %s %08lx-%08lx (after %08lx)", a, n->ln_Name ? n->ln_Name : "?", (ULONG)mh->mh_Lower, (ULONG)mh->mh_Upper, (ULONG)prev);
      else if (!s || (s & 7) || a + s > (ULONG)mh->mh_Upper || a + s < a)
        sprintf(bad, "chunk %08lx of %lu bytes (%s ends %08lx; after %08lx)", a, s, n->ln_Name ? n->ln_Name : "?", (ULONG)mh->mh_Upper, (ULONG)prev);
      else if (c->mc_Next && (ULONG)c->mc_Next <= a + s)
        sprintf(bad, "chunk %08lx of %lu bytes reaches its next, %08lx", a, s, (ULONG)c->mc_Next);
      else { sum += s; if (++count > 2000000) sprintf(bad, "more than 2000000 chunks in %s", n->ln_Name ? n->ln_Name : "?"); }
    }
    if (!bad[0] && sum != mh->mh_Free) sprintf(bad, "%s's chunks add up to %lu, mh_Free %lu", n->ln_Name ? n->ln_Name : "?", sum, (ULONG)mh->mh_Free);
  }
  Permit();
  if (bad[0]) { reported = 1; fprintf(qlog, "memcheck: SPOILT after %s: %s\n", where, bad); }
  else fprintf(qlog, "memcheck: ok after %s\n", where);
  fflush(qlog);
}
