#!/bin/sh
# Build a Debian .deb without dpkg-deb: a deb is an ar archive holding
# a control and a data tarball (Debian format 2.0).
#
# Usage: run from the repository root after building the Blood binary:
#   packaging/deb/build-deb.sh [output.deb]
set -eu

VERSION=$(sed -n 's/^const APP_VERSION: str = "\([^"]*\)"/\1/p' blood/src/main.blood | head -n1)
[ -n "$VERSION" ] || { echo "cannot read APP_VERSION from blood/src/main.blood" >&2; exit 1; }
[ -x blood/tiles ] || { echo "build first: (cd blood && blood build --release tiles.main -o tiles)" >&2; exit 1; }

STAGE="${TMPDIR:-/tmp}/tiles-deb.$$"
mkdir -p "$STAGE/DEBIAN" "$STAGE/usr/bin" \
         "$STAGE/usr/share/applications" \
         "$STAGE/usr/share/icons/hicolor/scalable/apps" \
         "$STAGE/usr/share/metainfo" \
         "$STAGE/usr/share/licenses/tiles/LICENSES"
cleanup() {
    command -v trash >/dev/null 2>&1 && trash -r "$STAGE" >/dev/null 2>&1 || true
}
trap cleanup EXIT

cat > "$STAGE/DEBIAN/control" <<EOF
Package: tiles
Version: $VERSION
Architecture: amd64
Maintainer: hakergeniusz <hakergeniusz@users.noreply.github.com>
Depends: libgtk-4-1, libadwaita-1-0
Section: games
Priority: optional
Homepage: https://github.com/hakergeniusz/tiles
Description: The classic 2048 puzzle, built with GTK4 and libadwaita
 Tiles is the classic 2048 puzzle as a native Linux desktop app:
 animated moves, Light/Sepia/Dark color modes, keyboard and on-screen
 controls and a persisted best score.
EOF

install -m755 blood/tiles "$STAGE/usr/bin/tiles"
install -m644 blood/data/io.github.hakergeniusz.Tiles.desktop.in \
        "$STAGE/usr/share/applications/io.github.hakergeniusz.Tiles.desktop"
install -m644 blood/data/icons/scalable/apps/io.github.hakergeniusz.Tiles.svg \
        "$STAGE/usr/share/icons/hicolor/scalable/apps/io.github.hakergeniusz.Tiles.svg"
install -m644 blood/data/io.github.hakergeniusz.Tiles.metainfo.xml \
        "$STAGE/usr/share/metainfo/"
install -m644 LICENSE "$STAGE/usr/share/licenses/tiles/LICENSE"
install -m644 NOTICE "$STAGE/usr/share/licenses/tiles/NOTICE"
install -m644 LICENSES/original-MIT.txt LICENSES/blood-gtk-MIT.txt \
        "$STAGE/usr/share/licenses/tiles/LICENSES/"

tar --sort=name --owner=root:0 --group=root:0 \
    -czf "$STAGE/control.tar.gz" -C "$STAGE" DEBIAN
tar --sort=name --owner=root:0 --group=root:0 \
    -czf "$STAGE/data.tar.gz" -C "$STAGE" usr
printf '2.0\n' > "$STAGE/debian-binary"

OUT="${1:-tiles_${VERSION}_amd64.deb}"
ar rc "$OUT" "$STAGE/debian-binary" "$STAGE/control.tar.gz" "$STAGE/data.tar.gz"
echo "built $OUT"
