#!/bin/sh
# Check that the installed game finds all its files, loads every level and keeps
# running. Needs no screen and no sound card.
set -u

GAME=$1
HOME=$(mktemp -d)
SDL_VIDEODRIVER=dummy
SDL_AUDIODRIVER=dummy
export HOME SDL_VIDEODRIVER SDL_AUDIODRIVER

# the sound is off by default, but its files should be checked as well
mkdir -p "$HOME/.xblast-relit/config"
printf '[sound]\nmode=Waveout\n' > "$HOME/.xblast-relit/config/xblast.cfg"

cd /
timeout 20 "$GAME" --check > "$HOME/output" 2>&1
RESULT=$?
tail -n 20 "$HOME/output"
# 124: the game was still running when the time was over
if [ $RESULT -ne 124 ]; then
	echo "The game stopped by itself with code $RESULT." >&2
	exit 1
fi
if grep -i "fail\|error\|cannot" "$HOME/output"; then
	exit 1
fi
echo "The game starts and runs."
