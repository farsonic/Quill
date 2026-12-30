/*
 * version.h - Quill's version, the one place it is set. main.c's $VER string, the About box, the
 * splash window and the File page's About all take it from here, and core/rexx.c's VERSION through
 * main.c; tests/test_wp_arexx.c checks README.md and tools/Install-Quill name the same version.
 * Test builds carry a -testN suffix so a crash report names the build.
 */
#ifndef QUILL_VERSION_H
#define QUILL_VERSION_H
#define QUILL_VERSION "0.16-test5"
#define QUILL_DATE    "30.12.2026"
#define QUILL_NAME    "Quill " QUILL_VERSION
#endif
