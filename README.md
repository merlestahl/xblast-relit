# XBlast Relit

![XBlast Relit: six players standing on a wall above the title](docs/banner.png)

**The fuse is lit again.** XBlast is a classic multiplayer bomb-laying game for
Linux, inspired by Bomberman (Dynablaster). It was created by Oliver Vogel in
1993, and development stopped around 2009. This project brings it back to life
on current Linux systems, and keeps the original look.

## Status

Local and network matches work, with sound and gamepads, for up to six players and
bots. The game is built, installed and tested automatically on Ubuntu 22.04 and
24.04, Debian 12 and 13, and Fedora 43 and 44. A few things are still to be
[tested by hand](#tests-by-hand).

- [x] Build with a current compiler
- [x] Automatic tests that the game rules stay the same
- [x] New SDL2 front end: resizable window, fullscreen, sound, Wayland
- [x] Easy play on the same Wi-Fi/LAN
- [x] Packages for Ubuntu, Debian and Fedora

## Install

Download the package for your system from the
[latest release](https://github.com/merlestahl/xblast-relit/releases/latest), open a
terminal in the download folder and install it.

On Ubuntu 22.04, Debian 12 or newer, with the `.deb` file:

```bash
sudo apt install ./xblast-relit_*.deb
```

On Fedora 43 or newer, with the `.rpm` file:

```bash
sudo dnf install ./xblast-relit-*.rpm
```

**XBlast Relit** is then in the menu with the other applications. The packages are
for 64-bit Intel and AMD computers.

### Build it yourself

On Ubuntu and Debian:

```bash
sudo apt install build-essential git pkg-config libsdl2-dev
git clone https://github.com/merlestahl/xblast-relit
cd xblast-relit
make deb
sudo apt install ./build/xblast-relit_*.deb
```

On Fedora:

```bash
sudo dnf install gcc git make rpm-build SDL2-devel
git clone https://github.com/merlestahl/xblast-relit
cd xblast-relit
make rpm
sudo dnf install ./build/x86_64/xblast-relit-*.rpm
```

The package in `build/` can be copied to other computers with the same or a newer
system; they do not need the tools in the first line.

To try the game without installing it, use `make run`.

## Play

In the menus, move with the arrow keys and choose with Return or Space. Karsten
and Tanja are already set up to share one keyboard, so **Start Local Game** and
**Start** are enough for a first match.

The window can have any size. Alt+Return switches to fullscreen and back. The sound
is off at first; to turn it on, choose **Waveout** under **Options → Sound**.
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

### Bots

Set **Maximum bots** before you start a match. Bots fill the free places, up to
six players in total. In a network game every computer can bring its own bots, but
real players come first: bots that find no free place stay out of the match.

During a match, F5 (right keyboard) or 3 (left keyboard) lets a bot play for you,
until you press a key again.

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

Ubuntu and Debian do not block anything by default, and neither does Fedora
Workstation for these ports. If a firewall is active on the
host, set **Use fixed UDP-ports** to "yes" when hosting and open these ports:

```bash
sudo ufw allow 16168/tcp
sudo ufw allow 16168:16173/udp
```

On Fedora, use `sudo firewall-cmd --add-port=16168/tcp --add-port=16168-16173/udp`
instead; this lasts until the next restart.

A firewall on a guest can keep the list empty, but **Connect ...** still works.

## Security

Network games are meant for a home network with people you trust. There is no
password and no encryption: anyone in the same network can join an open game or
read its messages, including the chat.

- Others can only connect while you host, on port 16168. Each guest also gets a UDP
  port of its own: a random one, or 16169 to 16173 with **Use fixed UDP-ports**.
- Do not play in public Wi-Fi networks.
- Do not forward these ports on your router. To play over the internet, use a VPN
  such as WireGuard.
- If you opened ports in a firewall, close them again after playing.

Data from other computers is checked before the game uses it. The game was tested
with damaged network messages, levels and pictures, and every change is checked for
memory errors. Still, no test finds every mistake. The game runs without special
rights and only writes to `~/.xblast-relit`.

## Tests

`make test` replays recorded rounds without a window and checks every step
against `tests/expected.txt`. It takes less than a second.

`make memtest` plays the same rounds with the memory checks of the compiler. GitHub
runs both tests on every change.

The recordings in `tests/demo` were played by bots. Together they use every
setting that occurs in at least three levels. If a rule is changed on purpose,
check the differences and copy `build/replay.txt` to `tests/expected.txt`.

More rounds can be recorded with `build/xblast-replay record`, or in the game
with the option "Record Demo".

### Tests by hand

These things need real computers and real players. The ticked ones have been tried:

Installing

- [x] Install the package on Ubuntu and start the game from the application menu.
      The icon is shown there and in the dock.
- [x] The same on Fedora.

At one computer

- [x] Sound and music come out of the loudspeakers without crackling. If it is
      silent, choose **Waveout** under **Options → Sound**.
- [x] Two players at one keyboard can move and drop bombs at the same time.
- [ ] A gamepad works, also when it is plugged in while the game is running.
- [x] Alt+Return switches to fullscreen and back, and the picture stays sharp and
      complete.

With two computers in the same Wi-Fi

- [x] **Search LAN** shows the game of the other computer.
- [x] **Connect ...** with the IP address works as well.
- [x] A whole match up to the winner runs smoothly, and both screens always show the
      same.
- [x] It also works the other way round, with the other computer as host.
- [ ] Ubuntu and Fedora can play against each other.
- [ ] Two players at one computer can play against the other computer.
- [ ] Close the game of a guest during a match with three players: the others can
      play on.
- [ ] Close the game of the host during a match: the guest returns to the menu and
      sees a message.
- [ ] If a VPN is in use: searching and joining work while it is connected.

## Ideas for later

- Some of the original levels have crude names or hints. They are kept as they
  were; an option to hide them would be nice.
- Rename levels and characters.
- More victory messages. So far the game shows "CONGRATULATIONS!" after every match,
  unless a player has set a message of their own under **Options → Players**.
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
