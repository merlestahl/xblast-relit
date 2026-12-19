#!/bin/sh
# Build a package from the files of "make install". Called by "make deb", which
# sets BUILD and VERSION. Needs only dpkg-dev, not debhelper.
set -eu
umask 022

ARCH=$(dpkg --print-architecture)
WORK=$BUILD/deb
ROOT=$WORK/root
DEB=$BUILD/xblast-relit_${VERSION}_$ARCH.deb
DOC=$ROOT/usr/share/doc/xblast-relit

# files of an older build must not get into the package
if [ -e "$WORK" ]; then
	echo "There is already a package build in $WORK. Please run \"make clean\" first." >&2
	exit 1
fi

# the same source always gives the same package
SOURCE_DATE_EPOCH=$(git log -1 --format=%ct 2>/dev/null || date +%s)
export SOURCE_DATE_EPOCH

mkdir -p "$ROOT/DEBIAN" "$WORK/debian" "$DOC"
make install DESTDIR="$ROOT" PREFIX=/usr
strip "$ROOT/usr/games/xblast-relit"
gzip -9n "$ROOT/usr/share/man/man6/xblast-relit.6"
install -m 644 packaging/copyright README.md "$DOC/"
{
	echo "xblast-relit ($VERSION) stable; urgency=medium"
	echo
	echo "  * See https://github.com/merlestahl/xblast-relit/commits for all changes."
	echo
	echo " -- Merle Stahl <77004130+merlestahl@users.noreply.github.com>  $(date -R -u -d "@$SOURCE_DATE_EPOCH")"
} | gzip -9n > "$DOC/changelog.gz"

# dpkg-shlibdeps finds out which library versions are needed
touch "$WORK/debian/control"
DEPENDS=$(cd "$WORK" && dpkg-shlibdeps -O root/usr/games/xblast-relit 2>/dev/null |
	sed -n 's/^shlibs:Depends=//p')
[ -n "$DEPENDS" ]
SIZE=$(du -sk --exclude=DEBIAN "$ROOT" | cut -f1)

sed -e "s/@VERSION@/$VERSION/" -e "s/@ARCH@/$ARCH/" -e "s/@SIZE@/$SIZE/" \
	-e "s/@DEPENDS@/$DEPENDS/" packaging/control.in > "$ROOT/DEBIAN/control"
(cd "$ROOT" && find usr -type f | LC_ALL=C sort | xargs -d '\n' md5sum > DEBIAN/md5sums)
find "$ROOT" -type d -exec chmod 755 {} +
chmod 644 "$ROOT/DEBIAN/control" "$ROOT/DEBIAN/md5sums"

dpkg-deb --root-owner-group --build "$ROOT" "$DEB"
