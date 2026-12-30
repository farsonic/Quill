/*
 * webp.h - WebP pictures read as RGBA (core/webp.c, Easel's decoder): lossy VP8, lossless VP8L,
 * VP8X with alpha, an animation's first frame. 1 if read (out filled), else 0 and err says why
 */
#ifndef QUILL_WEBP_H
#define QUILL_WEBP_H

#include "picfmt.h"

int webp_read(const u8 *d, size_t n, Rgba *out, char *err, size_t errcap);

#endif
