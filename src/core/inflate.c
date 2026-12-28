#include <string.h>

#include "core/inflate.h"

#define CB_HUFF_MAX_BITS  15
#define CB_HUFF_LITERALS  288
#define CB_HUFF_DISTANCES 30

typedef struct cb_bits {
    const u8 *data;
    size_t    len;
    size_t    pos;
    u32       buf;
    int       count;
    cb_bool   failed; /* ran past the end of the input */
} cb_bits;

/* A canonical Huffman code: how many codes have each length, and the symbols
 * in code order. */
typedef struct cb_huff {
    u16 count[CB_HUFF_MAX_BITS + 1];
    u16 symbol[CB_HUFF_LITERALS];
} cb_huff;

typedef struct cb_sink {
    u8    *out;
    size_t cap;
    size_t len;
} cb_sink;

/* Read n bits (0..16), least significant first. */
static u32 cb_get_bits(cb_bits *b, int n)
{
    u32 v;

    while (b->count < n) {
        if (b->pos >= b->len) {
            b->failed = CB_TRUE;
            return 0U;
        }
        b->buf |= (u32)b->data[b->pos++] << b->count;
        b->count += 8;
    }
    v = b->buf & (((u32)1 << n) - 1U);
    b->buf >>= n;
    b->count -= n;
    return v;
}

/* False if the lengths ask for more codes than a prefix code can hold. */
static cb_bool cb_huff_build(cb_huff *h, const u8 *lengths, int n)
{
    u16 offset[CB_HUFF_MAX_BITS + 1];
    int left;
    int len;
    int sym;

    memset(h->count, 0, sizeof(h->count));
    for (sym = 0; sym < n; ++sym) {
        h->count[lengths[sym]] += 1U;
    }
    left = 1;
    for (len = 1; len <= CB_HUFF_MAX_BITS; ++len) {
        left = left * 2 - (int)h->count[len];
        if (left < 0) {
            return CB_FALSE;
        }
    }
    offset[1] = 0U;
    for (len = 1; len < CB_HUFF_MAX_BITS; ++len) {
        offset[len + 1] = (u16)(offset[len] + h->count[len]);
    }
    for (sym = 0; sym < n; ++sym) {
        if (lengths[sym] != 0U) {
            h->symbol[offset[lengths[sym]]++] = (u16)sym;
        }
    }
    return CB_TRUE;
}

/* The next symbol, or -1 if the bits match no code. */
static int cb_huff_decode(cb_bits *b, const cb_huff *h)
{
    int code;
    int first;
    int index;
    int len;

    code = 0;
    first = 0;
    index = 0;
    for (len = 1; len <= CB_HUFF_MAX_BITS; ++len) {
        code |= (int)cb_get_bits(b, 1);
        if (b->failed) {
            return -1;
        }
        if (code - first < (int)h->count[len]) {
            return (int)h->symbol[index + code - first];
        }
        index += (int)h->count[len];
        first = (first + (int)h->count[len]) * 2;
        code *= 2;
    }
    return -1;
}

static cb_bool cb_inflate_stored(cb_bits *b, cb_sink *s)
{
    size_t n;
    size_t check;

    b->buf = 0U;
    b->count = 0;
    if (b->len - b->pos < 4U) {
        return CB_FALSE;
    }
    n     = (size_t)b->data[b->pos] | ((size_t)b->data[b->pos + 1U] << 8);
    check = (size_t)b->data[b->pos + 2U] | ((size_t)b->data[b->pos + 3U] << 8);
    b->pos += 4U;
    if ((n ^ 0xFFFFU) != check || b->len - b->pos < n || s->cap - s->len < n) {
        return CB_FALSE;
    }
    memcpy(s->out + s->len, b->data + b->pos, n);
    b->pos += n;
    s->len += n;
    return CB_TRUE;
}

static cb_bool cb_inflate_codes(cb_bits *b, cb_sink *s,
                                const cb_huff *lit, const cb_huff *dist)
{
    static const u16 len_base[29] = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51,
        59, 67, 83, 99, 115, 131, 163, 195, 227, 258
    };
    static const u8 len_extra[29] = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4,
        4, 5, 5, 5, 5, 0
    };
    static const u16 dist_base[30] = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385,
        513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577
    };
    static const u8 dist_extra[30] = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10,
        10, 11, 11, 12, 12, 13, 13
    };

    for (;;) {
        int sym;
        size_t len;
        size_t back;

        sym = cb_huff_decode(b, lit);
        if (sym < 0) {
            return CB_FALSE;
        }
        if (sym < 256) {
            if (s->len >= s->cap) {
                return CB_FALSE;
            }
            s->out[s->len++] = (u8)sym;
            continue;
        }
        if (sym == 256) {
            return CB_TRUE;
        }
        sym -= 257;
        if (sym >= 29) {
            return CB_FALSE;
        }
        len = (size_t)len_base[sym] + cb_get_bits(b, len_extra[sym]);
        sym = cb_huff_decode(b, dist);
        if (sym < 0 || sym >= CB_HUFF_DISTANCES) {
            return CB_FALSE;
        }
        back = (size_t)dist_base[sym] + cb_get_bits(b, dist_extra[sym]);
        if (b->failed || back > s->len || s->cap - s->len < len) {
            return CB_FALSE;
        }
        /* One byte at a time: a match may overlap what it is writing */
        while (len-- > 0U) {
            s->out[s->len] = s->out[s->len - back];
            s->len += 1U;
        }
    }
}

static cb_bool cb_inflate_fixed(cb_bits *b, cb_sink *s)
{
    cb_huff lit;
    cb_huff dist;
    u8 lengths[CB_HUFF_LITERALS];
    int i;

    for (i = 0; i < CB_HUFF_LITERALS; ++i) {
        lengths[i] = (u8)(i < 144 ? 8 : i < 256 ? 9 : i < 280 ? 7 : 8);
    }
    (void)cb_huff_build(&lit, lengths, CB_HUFF_LITERALS);
    for (i = 0; i < CB_HUFF_DISTANCES; ++i) {
        lengths[i] = 5U;
    }
    (void)cb_huff_build(&dist, lengths, CB_HUFF_DISTANCES);
    return cb_inflate_codes(b, s, &lit, &dist);
}

/* A block that carries its own Huffman codes, themselves Huffman coded. */
static cb_bool cb_inflate_dynamic(cb_bits *b, cb_sink *s)
{
    static const u8 order[19] = {
        16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
    };
    cb_huff lit;
    cb_huff dist;
    u8 lengths[286 + CB_HUFF_DISTANCES];
    int nlit;
    int ndist;
    int ncode;
    int i;

    nlit  = (int)cb_get_bits(b, 5) + 257;
    ndist = (int)cb_get_bits(b, 5) + 1;
    ncode = (int)cb_get_bits(b, 4) + 4;
    if (b->failed || nlit > 286 || ndist > CB_HUFF_DISTANCES) {
        return CB_FALSE;
    }

    memset(lengths, 0, sizeof(lengths));
    for (i = 0; i < ncode; ++i) {
        lengths[order[i]] = (u8)cb_get_bits(b, 3);
    }
    if (b->failed || !cb_huff_build(&lit, lengths, 19)) {
        return CB_FALSE;
    }

    i = 0;
    while (i < nlit + ndist) {
        int sym;
        int repeat;
        u8 value;

        sym = cb_huff_decode(b, &lit);
        if (sym < 0) {
            return CB_FALSE;
        }
        if (sym < 16) {
            lengths[i++] = (u8)sym;
            continue;
        }
        value = 0U;
        if (sym == 16) {
            if (i == 0) {
                return CB_FALSE;
            }
            value  = lengths[i - 1];
            repeat = 3 + (int)cb_get_bits(b, 2);
        } else if (sym == 17) {
            repeat = 3 + (int)cb_get_bits(b, 3);
        } else {
            repeat = 11 + (int)cb_get_bits(b, 7);
        }
        if (b->failed || i + repeat > nlit + ndist) {
            return CB_FALSE;
        }
        while (repeat-- > 0) {
            lengths[i++] = value;
        }
    }

    if (lengths[256] == 0U ||
        !cb_huff_build(&lit, lengths, nlit) ||
        !cb_huff_build(&dist, lengths + nlit, ndist)) {
        return CB_FALSE;
    }
    return cb_inflate_codes(b, s, &lit, &dist);
}

static u32 cb_adler32(const u8 *data, size_t len)
{
    u32 a;
    u32 b;
    size_t i;

    a = 1U;
    b = 0U;
    for (i = 0U; i < len; ++i) {
        a = (a + data[i]) % 65521U;
        b = (b + a) % 65521U;
    }
    return (b << 16) | a;
}

cb_bool cb_inflate_zlib(const u8 *in, size_t in_len,
                        u8 *out, size_t out_cap, size_t *out_len)
{
    cb_bits bits;
    cb_sink sink;
    u32 last;
    u32 want;

    if (!in || !out || !out_len || in_len < 6U) {
        return CB_FALSE;
    }
    /* Method 8 (deflate), header check, no preset dictionary */
    if ((in[0] & 0x0FU) != 8U || (in[0] >> 4) > 7U ||
        (((u32)in[0] << 8) | in[1]) % 31U != 0U || (in[1] & 0x20U) != 0U) {
        return CB_FALSE;
    }

    bits.data   = in + 2;
    bits.len    = in_len - 6U; /* the last four bytes are the checksum */
    bits.pos    = 0U;
    bits.buf    = 0U;
    bits.count  = 0;
    bits.failed = CB_FALSE;
    sink.out = out;
    sink.cap = out_cap;
    sink.len = 0U;

    do {
        u32 type;
        cb_bool ok;

        last = cb_get_bits(&bits, 1);
        type = cb_get_bits(&bits, 2);
        if (bits.failed || type == 3U) {
            return CB_FALSE;
        }
        ok = (type == 0U) ? cb_inflate_stored(&bits, &sink)
           : (type == 1U) ? cb_inflate_fixed(&bits, &sink)
                          : cb_inflate_dynamic(&bits, &sink);
        if (!ok || bits.failed) {
            return CB_FALSE;
        }
    } while (last == 0U);

    want = ((u32)in[in_len - 4U] << 24) | ((u32)in[in_len - 3U] << 16) |
           ((u32)in[in_len - 2U] << 8) | (u32)in[in_len - 1U];
    if (cb_adler32(out, sink.len) != want) {
        return CB_FALSE;
    }
    *out_len = sink.len;
    return CB_TRUE;
}
