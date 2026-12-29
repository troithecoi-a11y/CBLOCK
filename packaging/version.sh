#!/bin/sh
# Print the version number in include/core/version.h, such as 0.1.0
sed -n 's/^#define CB_VERSION_LABEL ".* \([0-9][0-9.]*\)"$/\1/p' \
    "$(dirname "$0")/../include/core/version.h"
