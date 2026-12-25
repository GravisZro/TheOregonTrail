#!/usr/bin/env bash
# Build a Debian package for one executable.
#
# Usage:
#   package-deb.sh <binary> <package> <version> <arch> <description> \
#                  <output-dir> [extra-deps]
#
# Dependencies are generated from the binary with dpkg-shlibdeps.  Use
# extra-deps for runtime dependencies that are dlopen()ed and therefore not
# visible in the ELF DT_NEEDED list (for example libasound2 for miniaudio).

set -euo pipefail

if [ "$#" -lt 6 ]; then
  echo "usage: $0 <binary> <package> <version> <arch> <description> <output-dir> [extra-deps]" >&2
  exit 2
fi

binary="$1"
package="$2"
version="$3"
arch="$4"
description="$5"
outdir="$6"
extra_deps="${7:-}"

if [ ! -f "$binary" ]; then
  echo "error: binary not found: $binary" >&2
  exit 1
fi
if ! command -v dpkg-shlibdeps >/dev/null 2>&1; then
  echo "error: dpkg-shlibdeps is required (install dpkg-dev)" >&2
  exit 1
fi

repo_root="$(cd "$(dirname "$0")/.." && pwd)"
maintainer="${MAINTAINER:-GravisZro <graviszro@users.noreply.github.com>}"

root="$(mktemp -d)"
work="$(mktemp -d)"
trap 'rm -rf "$root" "$work"' EXIT
chmod 755 "$root"

mkdir -p "$root/DEBIAN" "$root/usr/games" "$root/usr/share/doc/$package"
install -Dm755 "$binary" "$root/usr/games/$package"
install -Dm644 "$repo_root/LICENSE" "$root/usr/share/doc/$package/copyright"

# Install a menu entry only for the default package; the X11 and SDL2
# variants are command-line alternatives to the same game.
desktop="$repo_root/packaging/linux/oregontrail.desktop"
if [ "$package" = "oregontrail" ] && [ -f "$desktop" ]; then
  mkdir -p "$root/usr/share/applications"
  install -Dm644 "$desktop" "$root/usr/share/applications/oregontrail.desktop"
fi

installed_size="$(du -sk "$root" | cut -f1)"

mkdir -p "$work/debian"
cat > "$work/debian/control" <<EOF
Source: $package
Section: games
Priority: optional
Maintainer: $maintainer
Standards-Version: 4.6.2

Package: $package
Architecture: any
Depends: \${shlibs:Depends}
Description: $description
 The Oregon Trail (1990) reconstruction.
EOF

shlibs="$(cd "$work" && dpkg-shlibdeps -O -e"$root/usr/games/$package" |
  sed -n 's/^shlibs:Depends=//p')"
if [ -z "$shlibs" ]; then
  echo "warning: dpkg-shlibdeps found no shared-library dependencies" >&2
  shlibs="libc6"
fi

depends="$shlibs"
if [ -n "$extra_deps" ]; then
  depends="${depends}, ${extra_deps}"
fi
# Drop duplicate entries while preserving order.
depends="$(printf '%s\n' "$depends" | tr ',' '\n' |
  sed 's/^[[:space:]]*//; s/[[:space:]]*$//' |
  awk 'NF && !seen[$0]++' | paste -sd, -)"

cat > "$root/DEBIAN/control" <<EOF
Package: $package
Version: $version
Section: games
Priority: optional
Architecture: $arch
Maintainer: $maintainer
Installed-Size: $installed_size
Depends: $depends
Homepage: https://github.com/GravisZro/TheOregonTrail
Description: $description
 The Oregon Trail (1990) reconstruction.
EOF

mkdir -p "$outdir"
# Keep release asset names stable; the package version is in the control file.
dpkg-deb --root-owner-group --build "$root" \
  "$outdir/${package}_${arch}.deb"
