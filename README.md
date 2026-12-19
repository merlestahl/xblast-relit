# XBlast Relit

**The fuse is lit again.** XBlast is a classic multiplayer bomb-laying game for
Linux, inspired by Bomberman (Dynablaster). It was created by Oliver Vogel in
1993, and development stopped around 2009. This project brings it back to life
on current Linux systems, and keeps the original look.

## Status

Work in progress. The original X11 version builds and runs again on
Ubuntu 24.04, including local matches against bots.

- [x] Build with a current compiler
- [x] Automatic tests that the game rules stay the same
- [ ] New SDL2 front end: resizable window, fullscreen, sound, Wayland
- [ ] Easy play on the same Wi-Fi/LAN
- [ ] `.deb` package

There is **no sound yet**: the original used `/dev/dsp`, which current systems
no longer have.

## Build and run

```bash
sudo apt install build-essential pkg-config libx11-dev libxt-dev xfonts-75dpi xfonts-100dpi
make run
```

In the menus, move with the arrow keys and choose with Return or Space. Settings are
stored in `~/.xblast-relit`.

| Default keys | Left Keyboard | Right Keyboard |
| ------------ | ------------- | -------------- |
| Move         | W A S D       | arrow keys     |
| Bomb         | Space         | Return         |
| Special      | Tab           | right Shift    |
| Stop         | E             | right Ctrl     |
| Abort level  | F10           | F11            |
| Cancel abort | Z             | Backspace      |
| Pause        | P             | F12            |

Players stop when you release the key. For the classic feel, where players keep
walking until you press Stop, turn on **Use stop key** for a player under
**Options → Players**. Keys can be changed under **Options → Controls**.

## Tests

`make test` replays recorded rounds without a window and checks every step
against `tests/expected.txt`. It takes less than a second.

The recordings in `tests/demo` were played by bots. Together they use every
setting that occurs in at least three levels. If a rule is changed on purpose,
check the differences and copy `build/replay.txt` to `tests/expected.txt`.

More rounds can be recorded with `build/xblast-replay record`, or in the game
with the option "Record Demo".

## Ideas for later

- Some of the original levels have crude names or hints. They are kept as they
  were; an option to hide them would be nice.

## Credits and license

XBlast was created by Oliver Vogel, with Garth Denley, Norbert Nicolay and many
others; see `xblast/AUTHORS` and `xblast/ChangeLog`. XBlast TNT is by Koen and
Skywalker. This repository continues the history of the
[SourceForge project](https://sourceforge.net/projects/xblast/), taken from the
[Git conversion on Codeberg](https://codeberg.org/osgames/xblast).

Licensed under the GNU General Public License, version 2 or later; see
`xblast/COPYING`.
