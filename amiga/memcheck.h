/* memcheck.h - (testing) the free memory lists checked after each step (MEMCHECK=1); see memcheck.c */
#ifndef QUILL_MEMCHECK_H
#define QUILL_MEMCHECK_H
extern int memcheck_on;
void memcheck(const char *where);
#endif
