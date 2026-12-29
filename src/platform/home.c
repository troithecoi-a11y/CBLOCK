#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif

#include "core/log.h"
#include "platform/home.h"

cb_bool cb_home_join(char *out, size_t size, const char *dir, const char *name)
{
    if (strlen(dir) + 1U + strlen(name) + 1U > size) {
        return CB_FALSE;
    }
    strcpy(out, dir);
    strcat(out, "/");
    strcat(out, name);
    return CB_TRUE;
}

cb_bool cb_home_bundle_files(const char *exe, char *out, size_t size)
{
    static const char inside[] = ".app/Contents/MacOS/";
    const char *at;
    const char *next;
    size_t len;

    at = strstr(exe, inside);
    /* The last one, in case the app is kept inside another */
    while (at && (next = strstr(at + 1, inside)) != NULL) {
        at = next;
    }
    if (!at || strchr(at + sizeof(inside) - 1U, '/')) {
        return CB_FALSE;
    }
    len = (size_t)(at - exe) + strlen(".app/Contents/");
    if (len + sizeof("Resources") > size) {
        return CB_FALSE;
    }
    memcpy(out, exe, len);
    strcpy(out + len, "Resources");
    return CB_TRUE;
}

cb_bool cb_home_make_folder(const char *path)
{
    char part[CB_HOME_PATH_MAX];
    struct stat st;
    size_t i;
    size_t len;

    len = strlen(path);
    if (len == 0U || len >= sizeof(part)) {
        return CB_FALSE;
    }
    strcpy(part, path);
    for (i = 1U; i <= len; ++i) {
        if (part[i] == '/' || part[i] == '\0') {
            char kept = part[i];

            part[i] = '\0';
            if (mkdir(part, 0755) != 0 && errno != EEXIST &&
                stat(part, &st) != 0) {
                return CB_FALSE;
            }
            part[i] = kept;
        }
    }
    return (stat(path, &st) == 0 && S_ISDIR(st.st_mode)) ? CB_TRUE : CB_FALSE;
}

cb_bool cb_home_save_path(char *out, size_t size, const char *saves,
                          const char *name)
{
    if (saves[0] != '\0') {
        return cb_home_join(out, size, saves, name);
    }
    if (strlen(name) + 1U > size) {
        return CB_FALSE;
    }
    strcpy(out, name);
    return CB_TRUE;
}

/* The folder holding assets/, if the game is installed. */
static cb_bool cb_home_files(char *out, size_t size)
{
#if defined(__APPLE__)
    char exe[CB_HOME_PATH_MAX];
    uint32_t len;

    len = (uint32_t)sizeof(exe);
    return (_NSGetExecutablePath(exe, &len) == 0 &&
            cb_home_bundle_files(exe, out, size)) ? CB_TRUE : CB_FALSE;
#elif defined(CB_FILES_DIR)
    /* Set when building a package */
    if (sizeof(CB_FILES_DIR) > size) {
        return CB_FALSE;
    }
    strcpy(out, CB_FILES_DIR);
    return CB_TRUE;
#else
    (void)out;
    (void)size;
    return CB_FALSE;
#endif
}

/* The player's own folder for saves, by each system's custom. */
static cb_bool cb_home_saves(char *out, size_t size)
{
    const char *home;

    home = getenv("HOME");
#if defined(__APPLE__)
    return (home && home[0] == '/' &&
            cb_home_join(out, size, home,
                         "Library/Application Support/CBLOCK"))
               ? CB_TRUE : CB_FALSE;
#else
    {
        const char *data;

        data = getenv("XDG_DATA_HOME");
        if (data && data[0] == '/') {
            return cb_home_join(out, size, data, "cblock");
        }
    }
    return (home && home[0] == '/' &&
            cb_home_join(out, size, home, ".local/share/cblock"))
               ? CB_TRUE : CB_FALSE;
#endif
}

void cb_home_enter(char *saves, size_t size)
{
    char files[CB_HOME_PATH_MAX];

    saves[0] = '\0';
    if (!cb_home_files(files, sizeof(files))) {
        return;
    }
    if (chdir(files) != 0) {
        cb_log_error("Cannot open '%s'", files);
        return;
    }
    if (!cb_home_saves(saves, size)) {
        saves[0] = '\0';
        cb_log_warn("No home folder, so worlds cannot be saved");
    } else if (!cb_home_make_folder(saves)) {
        cb_log_warn("Cannot make '%s', so worlds cannot be saved", saves);
    }
}
