#include "inflate.h"
#include <string.h>
/* Short codes (up to 10 bits) are looked up in one step, longer ones are counted down bit by bit. */
struct Tree { unsigned short fast[1024], count[16], sym[288]; };       /* fast: symbol << 4 | length, 0 = longer */
struct In { const unsigned char *p, *e; unsigned bits; int n; };
static inline void fill(In &s) { while (s.n <= 24) { s.bits |= (unsigned)(s.p < s.e ? *s.p : 0) << s.n; s.p++; s.n += 8; } }
static inline unsigned take(In &s, int k) { fill(s); unsigned v = s.bits & ((1u << k) - 1); s.bits >>= k; s.n -= k; return v; }
static bool make(Tree &t, const unsigned char *len, int n) {
	memset(&t, 0, sizeof t); for (int i = 0; i < n; i++) t.count[len[i]]++;
	t.count[0] = 0; unsigned short at[16]; int left = 1; at[1] = 0;
	for (int i = 1; i < 16; i++) { left = left * 2 - t.count[i]; if (left < 0) return false; if (i < 15) at[i + 1] = at[i] + t.count[i]; }
	for (int i = 0; i < n; i++) if (len[i]) t.sym[at[len[i]]++] = i;
	int code = 0, k = 0;
	for (int l = 1; l <= 10; l++, code <<= 1) for (int c = 0; c < t.count[l]; c++, code++, k++) {
		int r = 0; for (int b = 0; b < l; b++) if (code >> b & 1) r |= 1 << (l - 1 - b);
		for (int x = r; x < 1024; x += 1 << l) t.fast[x] = t.sym[k] << 4 | l;
	}
	return true;
}
static int next(In &s, const Tree &t) {
	fill(s); int f = t.fast[s.bits & 1023];
	if (f) { s.bits >>= f & 15; s.n -= f & 15; return f >> 4; }
	int code = 0, first = 0, index = 0;
	for (int l = 1; l < 16; l++) {
		code |= s.bits & 1; s.bits >>= 1; s.n--;
		int c = t.count[l]; if (code - c < first) return t.sym[index + code - first];
		index += c; first = (first + c) << 1; code <<= 1;
	}
	return -1;
}
unsigned inflateRaw(const unsigned char *src, unsigned n, unsigned char *dst, unsigned cap) {
	static const unsigned short lb[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
	static const unsigned char le[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
	static const unsigned short db[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
	static const unsigned char de[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
	static Tree lit, dist; In s = {src, src + n, 0, 0}; unsigned o = 0; bool last;
	do {
		if (s.p > s.e + 8) return 0;
		last = take(s, 1); int kind = take(s, 2);
		if (kind == 0) {
			take(s, s.n & 7); unsigned len = take(s, 16); take(s, 16); if (o + len > cap) return 0;
			while (len && s.n >= 8) { dst[o++] = take(s, 8); len--; }
			/* fill() reads ahead: whole bytes that wait in it are taken above, the rest is copied */
			if (len) { if (s.p + len > s.e) return 0; memcpy(dst + o, s.p, len); s.p += len; o += len; s.bits = 0; s.n = 0; }
			continue;
		}
		if (kind == 3) return 0;
		unsigned char len[320];
		if (kind == 1) { for (int i = 0; i < 288; i++) len[i] = i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8; make(lit, len, 288); memset(len, 5, 30); make(dist, len, 30); }
		else {
			int nl = take(s, 5) + 257, nd = take(s, 5) + 1, nc = take(s, 4) + 4; static const unsigned char order[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
			if (nl > 286 || nd > 30) return 0;
			memset(len, 0, sizeof len); for (int i = 0; i < nc; i++) len[order[i]] = take(s, 3);
			if (!make(lit, len, 19)) return 0;
			for (int i = 0; i < nl + nd;) {
				int c = next(s, lit), rep, v = 0; if (c < 0) return 0;
				if (c < 16) { len[i++] = c; continue; }
				if (c == 16) { if (!i) return 0; v = len[i - 1]; rep = 3 + take(s, 2); } else rep = c == 17 ? 3 + take(s, 3) : 11 + take(s, 7);
				if (i + rep > nl + nd) return 0;
				while (rep--) len[i++] = v;
			}
			unsigned char dl[30]; memcpy(dl, len + nl, nd);
			if (!make(lit, len, nl) || !make(dist, dl, nd)) return 0;
		}
		for (;;) {
			int c = next(s, lit); if (c < 0 || s.p > s.e + 8) return 0;
			if (c < 256) { if (o >= cap) return 0; dst[o++] = c; continue; }
			if (c == 256) break;
			if ((c -= 257) > 28) return 0;
			unsigned l = lb[c] + take(s, le[c]); int d = next(s, dist); if (d < 0 || d > 29) return 0;
			unsigned back = db[d] + take(s, de[d]); if (back > o || o + l > cap) return 0;
			for (const unsigned char *q = dst + o - back; l--; o++, q++) dst[o] = *q;
		}
	} while (!last);
	return o;
}
