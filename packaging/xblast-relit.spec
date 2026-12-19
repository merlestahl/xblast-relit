# Package for Fedora, built by "make rpm" from the files of "make install".
%global debug_package %{nil}

Name:           xblast-relit
Version:        %{game_version}
Release:        1%{?dist}
Summary:        Multiplayer bomb-laying game
License:        GPL-2.0-or-later AND HPND AND MIT
URL:            https://github.com/merlestahl/xblast-relit
BuildRequires:  gcc
BuildRequires:  make
BuildRequires:  pkgconfig(sdl2)

%description
XBlast is a classic game for two to six players, inspired by Bomberman
(Dynablaster). Blast the others away and be the last one standing, in more
than a thousand levels. Play at one computer, over the local network or
against bots.

XBlast Relit brings the original of 1993 to 2009 to current systems with the
same look, a resizable window, sound and gamepads.

%install
make -C %{source_dir} install DESTDIR=%{buildroot} PREFIX=/usr BINDIR=/usr/bin
install -D -m 644 -t %{buildroot}%{_docdir}/%{name} %{source_dir}/README.md
install -D -m 644 -t %{buildroot}%{_licensedir}/%{name} \
	%{source_dir}/xblast/COPYING %{source_dir}/packaging/copyright

%files
%{_bindir}/%{name}
%{_datadir}/games/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
%{_mandir}/man6/%{name}.6*
%doc %{_docdir}/%{name}
%license %{_licensedir}/%{name}
