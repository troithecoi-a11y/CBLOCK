#ifndef CBLOCK_CORE_INFLATE_H
#define CBLOCK_CORE_INFLATE_H

#include "core/types.h"

/* Decompress a zlib stream (RFC 1950 / 1951) into out. Returns CB_FALSE for
 * damaged or truncated input, or output that does not fit in out_cap. */
cb_bool cb_inflate_zlib(const u8 *in, size_t in_len,
                        u8 *out, size_t out_cap, size_t *out_len);

#endif /* CBLOCK_CORE_INFLATE_H */
