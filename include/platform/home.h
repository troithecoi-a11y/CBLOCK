#ifndef CBLOCK_PLATFORM_HOME_H
#define CBLOCK_PLATFORM_HOME_H

#include "core/types.h"

/* Where the game's files and its saves are. Built from source, both are the
 * folder it is started in. Installed, the files are part of the package and
 * the saves belong to the player. */

#define CB_HOME_PATH_MAX 1024

/* Write "dir/name" to out. CB_FALSE if it does not fit. */
cb_bool cb_home_join(char *out, size_t size, const char *dir, const char *name);

/* The Resources folder of the Mac app that exe is inside. CB_FALSE if exe is
 * not in an app. */
cb_bool cb_home_bundle_files(const char *exe, char *out, size_t size);

/* Make a folder and any missing ones above it. */
cb_bool cb_home_make_folder(const char *path);

/* If the game is installed, move to the folder holding assets/ and write the
 * player's save folder, made if need be, to saves. If not, saves is "". Then
 * save paths go through cb_home_save_path. */
void cb_home_enter(char *saves, size_t size);

/* The full path of a save file: just its name when saves is "". */
cb_bool cb_home_save_path(char *out, size_t size, const char *saves,
                          const char *name);

#endif /* CBLOCK_PLATFORM_HOME_H */
