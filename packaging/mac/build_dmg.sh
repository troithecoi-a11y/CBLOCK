#!/bin/sh
# Build dist/CBLOCK-VERSION-mac-arm64.dmg. Run through "make dmg", on a Mac.
set -eu
cd "$(dirname "$0")/../.."

version=$(sh packaging/version.sh)
work=build/dmg
app=$work/image/CBLOCK.app
dmg=dist/CBLOCK-$version-mac-arm64.dmg

rm -rf "$work"
MACOSX_DEPLOYMENT_TARGET=11.0 make release BUILD_DIR="$work/bin" CC="cc -arch arm64"

mkdir -p "$app/Contents/MacOS" "$app/Contents/Resources"
cp "$work/bin/cblock" "$app/Contents/MacOS/CBLOCK"
sed "s/@VERSION@/$version/" packaging/mac/Info.plist > "$app/Contents/Info.plist"
plutil -lint "$app/Contents/Info.plist"
while read -r file; do
    mkdir -p "$app/Contents/Resources/$(dirname "$file")"
    cp "$file" "$app/Contents/Resources/$file"
done < packaging/files.txt

icons=$work/CBLOCK.iconset
mkdir -p "$icons"
for size in 16 32 128 256 512; do
    double=$((size * 2))
    sips -z $size $size packaging/icon.png --out "$icons/icon_${size}x$size.png" > /dev/null
    sips -z $double $double packaging/icon.png --out "$icons/icon_${size}x$size@2x.png" > /dev/null
done
iconutil -c icns "$icons" -o "$app/Contents/Resources/CBLOCK.icns"

# Signed without an Apple developer account: enough for Apple silicon to run
# it, but macOS still asks the player to allow it the first time
codesign --force --sign - "$app"
codesign --verify --strict "$app"

ln -s /Applications "$work/image/Applications"
mkdir -p dist
rm -f "$dmg"
hdiutil create -volname CBLOCK -srcfolder "$work/image" -fs HFS+ -format UDZO "$dmg"
