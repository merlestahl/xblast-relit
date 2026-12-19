# XBlast Relit

**The fuse is lit again.** XBlast is a classic multiplayer bomb-laying game for
Linux, inspired by Bomberman (Dynablaster). It was created by Oliver Vogel in
1993, and development stopped around 2009. This project brings it back to life
on current Linux systems, and keeps the original look.

## Status

Work in progress. The original X11 version builds and runs again on
Ubuntu 24.04, including local matches against bots.

- [x] Build with a current compiler
- [ ] Automatic tests that the game rules stay the same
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

In the menus, move with the arrow keys and choose with Space. Settings are
stored in `~/.xblast-relit`.

| Default keys | Right Keyboard | Left Keyboard |
| ------------ | -------------- | ------------- |
| Move         | numpad 8 4 2 6 | T F B H       |
| Stop         | numpad 5       | G             |
| Bomb         | numpad 0       | Space         |
| Special      | Return         | Tab           |

## Credits and license

XBlast was created by Oliver Vogel, with Garth Denley, Norbert Nicolay and many
others; see `xblast/AUTHORS` and `xblast/ChangeLog`. XBlast TNT is by Koen and
Skywalker. This repository continues the history of the
[SourceForge project](https://sourceforge.net/projects/xblast/), taken from the
[Git conversion on Codeberg](https://codeberg.org/osgames/xblast).

Licensed under the GNU General Public License, version 2 or later; see
`xblast/COPYING`.
