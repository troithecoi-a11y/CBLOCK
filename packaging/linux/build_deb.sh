#!/bin/sh
# Build dist/cblock_VERSION_ARCH.deb. Run through "make deb".
set -eu
cd "$(dirname "$0")/../.."
umask 022

version=$(sh packaging/version.sh)
arch=$(dpkg --print-architecture)
work=build/deb
root=$work/root
files=/usr/share/games/cblock

rm -rf "$work"
make release BUILD_DIR="$work/bin" FILES_DIR="$files"

install -D -s -m 755 "$work/bin/cblock" "$root/usr/games/cblock"
while read -r file; do
    install -D -m 644 "$file" "$root$files/$file"
done < packaging/files.txt
install -D -m 644 packaging/linux/cblock.desktop \
    "$root/usr/share/applications/cblock.desktop"
for size in 48 128 256; do
    dir=$root/usr/share/icons/hicolor/${size}x$size/apps
    mkdir -p "$dir"
    convert packaging/icon.png -resize ${size}x$size -strip "$dir/cblock.png"
done

doc=$root/usr/share/doc/cblock
mkdir -p "$doc"
cat > "$doc/copyright" <<EOF
CBLOCK
Source: https://github.com/troithecoi-a11y/CBLOCK
Copyright: 2026 troithecoi-a11y
EOF
printf 'cblock (%s) stable; urgency=medium\n\n  * See https://github.com/troithecoi-a11y/CBLOCK/releases\n\n -- troithecoi-a11y <troithecoi-a11y@users.noreply.github.com>  %s\n' \
    "$version" "$(LC_ALL=C date -u -R)" | gzip -9n > "$doc/changelog.gz"

# Let Debian's own tool work out which library packages are needed
mkdir -p "$work/debian" "$root/DEBIAN"
printf 'Source: cblock\n\nPackage: cblock\nArchitecture: any\n' > "$work/debian/control"
depends=$(cd "$work" && dpkg-shlibdeps -O root/usr/games/cblock |
          sed -n 's/^shlibs:Depends=//p')
test -n "$depends"
cat > "$root/DEBIAN/control" <<EOF
Package: cblock
Version: $version
Architecture: $arch
Maintainer: troithecoi-a11y <troithecoi-a11y@users.noreply.github.com>
Installed-Size: $(du -sk "$root/usr" | cut -f1)
Depends: $depends
Section: games
Priority: optional
Homepage: https://github.com/troithecoi-a11y/CBLOCK
Description: block-building game played with a controller
 Explore a randomly generated world of hills, seas and caves, and build
 with 48 kinds of block. A game controller is needed: there are no keyboard
 or mouse controls.
EOF

mkdir -p dist
dpkg-deb --root-owner-group -Zxz --build "$root" "dist/cblock_${version}_$arch.deb"
