#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cb_gl.h"
#include "core/inflate.h"
#include "core/log.h"
#include "gfx/texture.h"

/* Keeps the size arithmetic below from overflowing */
#define CB_PNG_SIZE_MAX 4096U

static u32 cb_read_be32(const u8 *p)
{
    return ((u32)p[0] << 24) |
           ((u32)p[1] << 16) |
           ((u32)p[2] << 8)  |
           ((u32)p[3]);
}

static u8 cb_paeth(u8 a, u8 b, u8 c)
{
    int p;
    int pa;
    int pb;
    int pc;

    p  = (int)a + (int)b - (int)c;
    pa = p - (int)a;
    if (pa < 0) pa = -pa;
    pb = p - (int)b;
    if (pb < 0) pb = -pb;
    pc = p - (int)c;
    if (pc < 0) pc = -pc;

    if (pa <= pb && pa <= pc) return a;
    if (pb <= pc) return b;
    return c;
}

static u8 *cb_read_binary_file(const char *path, size_t *out_size)
{
    FILE *fp;
    long len;
    u8 *buf;
    size_t nread;

    fp = fopen(path, "rb");
    if (!fp) {
        cb_log_error("cb_texture_load_png: cannot open '%s'", path);
        return NULL;
    }
    if (fseek(fp, 0L, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    len = ftell(fp);
    if (len <= 0L || fseek(fp, 0L, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }
    buf = (u8 *)malloc((size_t)len);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    nread = fread(buf, 1U, (size_t)len, fp);
    fclose(fp);
    if (nread != (size_t)len) {
        free(buf);
        return NULL;
    }
    *out_size = (size_t)len;
    return buf;
}

cb_bool cb_png_decode(const u8 *data, size_t size,
                                  s32 *out_w, s32 *out_h, u8 **out_rgba)
{
    static const u8 sig[8] = { 137U, 80U, 78U, 71U, 13U, 10U, 26U, 10U };
    size_t pos;
    u32 w;
    u32 h;
    u8 bit_depth;
    u8 color_type;
    u8 *idat;
    size_t idat_len;
    size_t bpp;
    size_t stride;
    size_t raw_len;
    size_t got;
    u8 *raw;
    u8 *rgba;
    u32 y;
    u32 x;

    if (size < 33U || memcmp(data, sig, 8U) != 0) {
        cb_log_error("PNG signature invalid");
        return CB_FALSE;
    }

    w = 0U;
    h = 0U;
    bit_depth = 0U;
    color_type = 0U;
    idat = NULL;
    idat_len = 0U;
    pos = 8U;

    while (pos + 12U <= size) {
        u32 clen;
        const u8 *ctype;
        const u8 *cdata;

        clen  = cb_read_be32(data + pos);
        ctype = data + pos + 4U;
        cdata = data + pos + 8U;
        if (pos + 12U + (size_t)clen > size) {
            break;
        }

        if (memcmp(ctype, "IHDR", 4U) == 0 && clen >= 13U) {
            w = cb_read_be32(cdata);
            h = cb_read_be32(cdata + 4U);
            bit_depth  = cdata[8];
            color_type = cdata[9];
        } else if (memcmp(ctype, "IDAT", 4U) == 0 && clen > 0U) {
            u8 *next;

            next = (u8 *)realloc(idat, idat_len + (size_t)clen);
            if (!next) {
                free(idat);
                return CB_FALSE;
            }
            idat = next;
            memcpy(idat + idat_len, cdata, (size_t)clen);
            idat_len += (size_t)clen;
        } else if (memcmp(ctype, "IEND", 4U) == 0) {
            break;
        }

        pos += 12U + (size_t)clen;
    }

    if (w == 0U || h == 0U || w > CB_PNG_SIZE_MAX || h > CB_PNG_SIZE_MAX ||
        bit_depth != 8U ||
        (color_type != 6U && color_type != 2U) || !idat) {
        cb_log_error("Unsupported PNG format (w=%u h=%u depth=%u type=%u)",
                     (unsigned)w, (unsigned)h, (unsigned)bit_depth, (unsigned)color_type);
        free(idat);
        return CB_FALSE;
    }

    bpp     = (color_type == 6U) ? 4U : 3U;
    stride  = (size_t)w * bpp;
    raw_len = (size_t)h * (stride + 1U);
    raw     = (u8 *)malloc(raw_len);
    if (!raw) {
        free(idat);
        return CB_FALSE;
    }

    if (!cb_inflate_zlib(idat, idat_len, raw, raw_len, &got) || got != raw_len) {
        cb_log_error("PNG image data is damaged");
        free(raw);
        free(idat);
        return CB_FALSE;
    }
    free(idat);

    /* Unfilter scanlines in-place */
    for (y = 0U; y < h; ++y) {
        u8 *row;
        u8 *prev;
        u8 filter;
        size_t i;

        row    = raw + (size_t)y * (stride + 1U) + 1U;
        prev   = (y > 0U) ? (raw + (size_t)(y - 1U) * (stride + 1U) + 1U) : NULL;
        filter = row[-1];

        for (i = 0U; i < stride; ++i) {
            u8 a;
            u8 b;
            u8 c;

            a = (i >= bpp) ? row[i - bpp] : 0U;
            b = prev ? prev[i] : 0U;
            c = (prev && i >= bpp) ? prev[i - bpp] : 0U;

            if (filter == 1U) {
                row[i] = (u8)(row[i] + a);
            } else if (filter == 2U) {
                row[i] = (u8)(row[i] + b);
            } else if (filter == 3U) {
                row[i] = (u8)(row[i] + (u8)(((int)a + (int)b) / 2));
            } else if (filter == 4U) {
                row[i] = (u8)(row[i] + cb_paeth(a, b, c));
            }
        }
    }

    rgba = (u8 *)malloc((size_t)w * (size_t)h * 4U);
    if (!rgba) {
        free(raw);
        return CB_FALSE;
    }

    for (y = 0U; y < h; ++y) {
        const u8 *src_row;
        u8 *dst_row;

        src_row = raw + (size_t)y * (stride + 1U) + 1U;
        dst_row = rgba + (size_t)y * (size_t)w * 4U;
        if (bpp == 4U) {
            memcpy(dst_row, src_row, (size_t)w * 4U);
        } else {
            for (x = 0U; x < w; ++x) {
                dst_row[x * 4U + 0U] = src_row[x * 3U + 0U];
                dst_row[x * 4U + 1U] = src_row[x * 3U + 1U];
                dst_row[x * 4U + 2U] = src_row[x * 3U + 2U];
                dst_row[x * 4U + 3U] = 255U;
            }
        }
    }

    free(raw);
    *out_w    = (s32)w;
    *out_h    = (s32)h;
    *out_rgba = rgba;
    return CB_TRUE;
}

cb_bool cb_texture_load_png(cb_texture *tex, const char *path)
{
    u8 *file_data;
    size_t file_size;
    u8 *rgba;
    s32 w;
    s32 h;
    GLuint id;

    if (!tex || !path) {
        return CB_FALSE;
    }
    tex->id     = 0U;
    tex->width  = 0;
    tex->height = 0;

    file_data = cb_read_binary_file(path, &file_size);
    if (!file_data) {
        return CB_FALSE;
    }

    rgba = NULL;
    w = 0;
    h = 0;
    if (!cb_png_decode(file_data, file_size, &w, &h, &rgba)) {
        free(file_data);
        return CB_FALSE;
    }
    free(file_data);

    id = 0U;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)w, (GLsizei)h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glBindTexture(GL_TEXTURE_2D, 0);

    free(rgba);

    tex->id     = (u32)id;
    tex->width  = w;
    tex->height = h;
    cb_log_info("Loaded texture '%s' (%dx%d)", path, (int)w, (int)h);
    return CB_TRUE;
}

void cb_texture_bind(const cb_texture *tex, u32 slot)
{
    glActiveTexture((GLenum)(GL_TEXTURE0 + slot));
    glBindTexture(GL_TEXTURE_2D, tex ? (GLuint)tex->id : 0U);
}

void cb_texture_destroy(cb_texture *tex)
{
    GLuint id;

    if (!tex) {
        return;
    }
    if (tex->id != 0U) {
        id = (GLuint)tex->id;
        glDeleteTextures(1, &id);
        tex->id = 0U;
    }
    tex->width  = 0;
    tex->height = 0;
}

void cb_atlas_get_uv(u8 tile_id, f32 *u0, f32 *v0, f32 *u1, f32 *v1)
{
    int col;
    int row;
    f32 step;
    f32 eps;

    col  = (int)(tile_id % CB_ATLAS_GRID_SIZE);
    row  = (int)(tile_id / CB_ATLAS_GRID_SIZE);
    step = 1.0f / (f32)CB_ATLAS_GRID_SIZE;
    eps  = 0.0005f;

    if (u0) *u0 = (f32)col * step + eps;
    if (v0) *v0 = (f32)row * step + eps;
    if (u1) *u1 = (f32)(col + 1) * step - eps;
    if (v1) *v1 = (f32)(row + 1) * step - eps;
}
