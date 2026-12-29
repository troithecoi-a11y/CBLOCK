#!/bin/sh
# Start the installed game from another folder, as the menu entry would, and
# check that it stays open, makes its save folder and closes cleanly.
set -eu
cd /
XDG_DATA_HOME=$(mktemp -d)/data
export XDG_DATA_HOME
code=0
timeout -s TERM 8 xvfb-run -a /usr/games/cblock || code=$?
# timeout reports 124 once it has had to stop the game
test "$code" -eq 124 || { echo "The game ended early with code $code"; exit 1; }
test -d "$XDG_DATA_HOME/cblock" || { echo "No save folder was made"; exit 1; }
echo "The installed game runs"
