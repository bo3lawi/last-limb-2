#pragma once
/* A small inflate (RFC 1951, no zlib head), written for this game. Returns the number of bytes made, 0 when something is wrong. */
unsigned inflateRaw(const unsigned char *src, unsigned n, unsigned char *dst, unsigned cap);
