#!/bin/sh
set -e
cd "$(dirname "$0")/.."
ROOT=$(pwd)
APP=universal-analyzer
VERSION=1.0.0
ARCH=$(dpkg --print-architecture)
PKG="$ROOT/build/package-root"
DEB="$ROOT/build/${APP}_${VERSION}_${ARCH}.deb"

test -x build/analyzer-gtk || { echo "run ./build.sh first"; exit 1; }
rm -rf "$PKG"
mkdir -p "$PKG/DEBIAN" \
         "$PKG/usr/bin" \
         "$PKG/usr/share/applications" \
         "$PKG/usr/share/icons/hicolor/scalable/apps" \
         "$PKG/usr/share/doc/$APP"

# 1. Install Executable
install -m 0755 build/analyzer-gtk "$PKG/usr/bin/$APP"

# 2. Install Desktop Entry and Icon
install -m 0644 desktop/universal-analyzer.desktop "$PKG/usr/share/applications/$APP.desktop"
cat > "$PKG/usr/share/icons/hicolor/scalable/apps/$APP.svg" <<'SVG'
<svg xmlns="http://www.w3.org/2000/svg" width="128" height="128" viewBox="0 0 128 128">
  <rect width="128" height="128" rx="18" fill="#0e1116"/>
  <path d="M64 18 L106 64 L64 110 L22 64 Z" fill="none" stroke="#58a6ff" stroke-width="5"/>
  <circle cx="64" cy="64" r="12" fill="#58a6ff"/>
</svg>
SVG

# 3. Include Source and Docs
cp -r docs/* "$PKG/usr/share/doc/$APP/" 2>/dev/null || true
cp README.md "$PKG/usr/share/doc/$APP/" 2>/dev/null || true
tar -czf "$PKG/usr/share/doc/$APP/source.tar.gz" -C "$ROOT" src Makefile build.sh

# 4. Create Control File
SIZE=$(du -sk "$PKG/usr" | cut -f1)
cat > "$PKG/DEBIAN/control" <<CTRL
Package: $APP
Version: $VERSION
Section: devel
Priority: optional
Architecture: $ARCH
Installed-Size: $SIZE
Maintainer: Mayuu <mayuu@mayuunix>
Depends: libgtk-3-0 | libgtk-3-0t64, gcc, tcc, make, libc6-dev, gcc, tcc, make, libc6-dev
Description: MayuuniX Universal Analyzer
 Project-study workbench. Inspects source, binaries and
 dependencies. Produces evidence-linked verdicts. Offline.
 .
 Includes source code at /usr/share/doc/universal-analyzer/source.tar.gz
 Recommended: Install cosmocc manually for cross-platform C builds.
 Recommended: Install cosmocc manually for cross-platform C builds.
CTRL

# 5. Build Package
dpkg-deb --build --root-owner-group "$PKG" "$DEB"
echo "Deb created: $DEB"
