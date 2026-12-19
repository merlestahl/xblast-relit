# XBlast Relit

**The fuse is lit again.** XBlast is a classic multiplayer bomb-laying game for
Linux, inspired by Bomberman (Dynablaster). It was created by Oliver Vogel in
1993, and development stopped around 2009. This project brings it back to life
on current Linux systems, and keeps the original look.

## Status

Work in progress. Local matches work on Ubuntu 24.04, with sound and gamepads,
for up to six players and bots. Network matches work between several copies on
one computer; a test with two computers is still to come.

- [x] Build with a current compiler
- [x] Automatic tests that the game rules stay the same
- [x] New SDL2 front end: resizable window, fullscreen, sound, Wayland
- [ ] Easy play on the same Wi-Fi/LAN
- [ ] `.deb` package

## Build and run

```bash
sudo apt install build-essential pkg-config libsdl2-dev
make run
```

In the menus, move with the arrow keys and choose with Return or Space. Alex and
Olaf are already set up to share one keyboard, so **Start Local Game** and
**Start** are enough for a first match.

The window can have any size. Alt+Return switches to fullscreen and back.
Settings are stored in `~/.xblast-relit`.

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

Up to four gamepads can be plugged in at any time. Move with the cross or the left
stick, A drops a bomb, B, X or Y use the special, and Start pauses. Choose who
plays with which gamepad in the menu before a match.

## Play over the network

All computers need to be in the same Wi-Fi or LAN and run the same version.

1. One player hosts: **Create Network Game** → **Continue** → **Continue**. The
   game now waits for guests.
2. The others join: **Join Network Game** → **Search LAN**, then choose the game
   from the list.
3. When everybody is there, the host chooses **Start**.

Up to six computers can take part, with at most six players in total. If a
player disappears, the others can play on after about ten seconds. If the host
disappears, the match is over.

If the list stays empty, choose **Connect ...** instead and enter the IP address
of the host, which `hostname -I` shows there. Some guest Wi-Fi networks do not let
computers talk to each other at all; use another network then.

Ubuntu and Debian do not block anything by default. If a firewall is active on the
host, set **Use fixed UDP-ports** to "yes" when hosting and open these ports:

```bash
sudo ufw allow 16168/tcp
sudo ufw allow 16168:16173/udp
```

A firewall on a guest can keep the list empty, but **Connect ...** still works.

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
- Rename levels and characters.
- Improve the icon. The first one is put together from pictures of the game.
- Put the game in the App Center of Ubuntu.
- Menus in German and French. Unfinished translations are in the history, in
  `xblast/po` at the tag `original-2009`.

## Credits and license

XBlast was created by Oliver Vogel, with Garth Denley, Norbert Nicolay and many
others; see `xblast/AUTHORS` and `xblast/ChangeLog`. XBlast TNT is by Koen and
Skywalker. This repository continues the history of the
[SourceForge project](https://sourceforge.net/projects/xblast/), taken from the
[Git conversion on Codeberg](https://codeberg.org/osgames/xblast).

Licensed under the GNU General Public License, version 2 or later; see
`xblast/COPYING`.
