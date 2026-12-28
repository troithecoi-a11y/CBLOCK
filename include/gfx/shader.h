#ifndef CBLOCK_GFX_SHADER_H
#define CBLOCK_GFX_SHADER_H

#include "core/types.h"
#include "core/math.h"

/* Read an entire text file into a heap-allocated NUL-terminated string.
 * Caller is responsible for calling free() on the returned buffer.
 * Returns NULL on failure.
 */
char *cb_read_text_file(const char *path);

typedef struct cb_shader {
    u32 id;
} cb_shader;

cb_bool cb_shader_load_source(cb_shader *shader, const char *vert_src, const char *frag_src);
cb_bool cb_shader_load_files(cb_shader *shader, const char *vert_path, const char *frag_path);
void    cb_shader_use(const cb_shader *shader);
void    cb_shader_destroy(cb_shader *shader);

void    cb_shader_set_s32(const cb_shader *shader, const char *name, s32 value);
void    cb_shader_set_f32(const cb_shader *shader, const char *name, f32 value);
void    cb_shader_set_vec2(const cb_shader *shader, const char *name, cb_vec2 value);
void    cb_shader_set_vec3(const cb_shader *shader, const char *name, cb_vec3 value);
void    cb_shader_set_mat4(const cb_shader *shader, const char *name, const cb_mat4 *value);

#endif /* CBLOCK_GFX_SHADER_H */
