#include <stdio.h>
#include <stdlib.h>

#include "cb_gl.h"
#include "core/log.h"
#include "gfx/shader.h"

char *cb_read_text_file(const char *path)
{
    FILE *fp;
    long len;
    char *buf;
    size_t nread;

    if (!path) {
        cb_log_error("cb_read_text_file: NULL path");
        return NULL;
    }

    fp = fopen(path, "rb");
    if (!fp) {
        cb_log_error("cb_read_text_file: failed to open '%s'", path);
        return NULL;
    }

    if (fseek(fp, 0L, SEEK_END) != 0) {
        cb_log_error("cb_read_text_file: fseek failed for '%s'", path);
        fclose(fp);
        return NULL;
    }

    len = ftell(fp);
    if (len < 0L) {
        cb_log_error("cb_read_text_file: ftell failed for '%s'", path);
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, 0L, SEEK_SET) != 0) {
        cb_log_error("cb_read_text_file: rewind failed for '%s'", path);
        fclose(fp);
        return NULL;
    }

    buf = (char *)malloc((size_t)len + 1U);
    if (!buf) {
        cb_log_error("cb_read_text_file: out of memory reading '%s'", path);
        fclose(fp);
        return NULL;
    }

    nread = fread(buf, 1U, (size_t)len, fp);
    fclose(fp);

    if (nread != (size_t)len) {
        cb_log_error("cb_read_text_file: short read for '%s'", path);
        free(buf);
        return NULL;
    }

    buf[len] = '\0';
    return buf;
}

static GLuint cb_compile_stage(GLenum stage, const char *src, const char *label)
{
    GLuint id;
    GLint ok;
    GLint log_len;
    char *log_buf;

    id = glCreateShader(stage);
    if (id == 0U) {
        cb_log_error("glCreateShader failed for %s shader", label);
        return 0U;
    }

    glShaderSource(id, 1, &src, NULL);
    glCompileShader(id);

    ok = GL_FALSE;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        log_len = 0;
        glGetShaderiv(id, GL_INFO_LOG_LENGTH, &log_len);
        if (log_len > 1) {
            log_buf = (char *)malloc((size_t)log_len);
            if (log_buf) {
                glGetShaderInfoLog(id, log_len, NULL, log_buf);
                cb_log_error("%s shader compile error:\n%s", label, log_buf);
                free(log_buf);
            }
        } else {
            cb_log_error("%s shader compile error (no log)", label);
        }
        glDeleteShader(id);
        return 0U;
    }

    return id;
}

cb_bool cb_shader_load_source(cb_shader *shader, const char *vert_src, const char *frag_src)
{
    GLuint vert;
    GLuint frag;
    GLuint prog;
    GLint ok;
    GLint log_len;
    char *log_buf;

    if (!shader || !vert_src || !frag_src) {
        cb_log_error("cb_shader_load_source: NULL argument");
        return CB_FALSE;
    }

    shader->id = 0U;

    vert = cb_compile_stage(GL_VERTEX_SHADER, vert_src, "vertex");
    if (vert == 0U) {
        return CB_FALSE;
    }

    frag = cb_compile_stage(GL_FRAGMENT_SHADER, frag_src, "fragment");
    if (frag == 0U) {
        glDeleteShader(vert);
        return CB_FALSE;
    }

    prog = glCreateProgram();
    if (prog == 0U) {
        cb_log_error("glCreateProgram failed");
        glDeleteShader(vert);
        glDeleteShader(frag);
        return CB_FALSE;
    }

    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);

    glDetachShader(prog, vert);
    glDetachShader(prog, frag);
    glDeleteShader(vert);
    glDeleteShader(frag);

    ok = GL_FALSE;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        log_len = 0;
        glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &log_len);
        if (log_len > 1) {
            log_buf = (char *)malloc((size_t)log_len);
            if (log_buf) {
                glGetProgramInfoLog(prog, log_len, NULL, log_buf);
                cb_log_error("Shader program link error:\n%s", log_buf);
                free(log_buf);
            }
        } else {
            cb_log_error("Shader program link error (no log)");
        }
        glDeleteProgram(prog);
        return CB_FALSE;
    }

    shader->id = (u32)prog;
    return CB_TRUE;
}

cb_bool cb_shader_load_files(cb_shader *shader, const char *vert_path, const char *frag_path)
{
    char *vert_src;
    char *frag_src;
    cb_bool ok;

    if (!shader) {
        return CB_FALSE;
    }
    shader->id = 0U;

    vert_src = cb_read_text_file(vert_path);
    if (!vert_src) {
        return CB_FALSE;
    }

    frag_src = cb_read_text_file(frag_path);
    if (!frag_src) {
        free(vert_src);
        return CB_FALSE;
    }

    ok = cb_shader_load_source(shader, vert_src, frag_src);
    free(vert_src);
    free(frag_src);
    return ok;
}

void cb_shader_use(const cb_shader *shader)
{
    glUseProgram(shader ? (GLuint)shader->id : 0U);
}

void cb_shader_destroy(cb_shader *shader)
{
    if (shader && shader->id != 0U) {
        glDeleteProgram((GLuint)shader->id);
        shader->id = 0U;
    }
}

static GLint cb_shader_loc(const cb_shader *shader, const char *name)
{
    if (!shader || shader->id == 0U || !name) {
        return -1;
    }
    return glGetUniformLocation((GLuint)shader->id, name);
}

void cb_shader_set_s32(const cb_shader *shader, const char *name, s32 value)
{
    GLint loc;

    loc = cb_shader_loc(shader, name);
    if (loc >= 0) {
        glUniform1i(loc, (GLint)value);
    }
}

void cb_shader_set_f32(const cb_shader *shader, const char *name, f32 value)
{
    GLint loc;

    loc = cb_shader_loc(shader, name);
    if (loc >= 0) {
        glUniform1f(loc, (GLfloat)value);
    }
}

void cb_shader_set_vec2(const cb_shader *shader, const char *name, cb_vec2 value)
{
    GLint loc;

    loc = cb_shader_loc(shader, name);
    if (loc >= 0) {
        glUniform2f(loc, (GLfloat)value.x, (GLfloat)value.y);
    }
}

void cb_shader_set_vec3(const cb_shader *shader, const char *name, cb_vec3 value)
{
    GLint loc;

    loc = cb_shader_loc(shader, name);
    if (loc >= 0) {
        glUniform3f(loc, (GLfloat)value.x, (GLfloat)value.y, (GLfloat)value.z);
    }
}

void cb_shader_set_mat4(const cb_shader *shader, const char *name, const cb_mat4 *value)
{
    GLint loc;

    if (!value) {
        return;
    }
    loc = cb_shader_loc(shader, name);
    if (loc >= 0) {
        glUniformMatrix4fv(loc, 1, GL_FALSE, (const GLfloat *)value->m);
    }
}
