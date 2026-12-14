#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
config=${1:-Release}
case "$config:${2:-}" in
    Release:|Debug:|Release:--appimage) ;;
    *) echo "Aufruf: $0 [Debug | Release [--appimage]]" >&2; exit 2 ;;
esac
out="$PWD/out/linux/$config"
name=HeizkalenderInstallationQT
cmake -S . -B "$out" -G Ninja -DCMAKE_BUILD_TYPE="$config"
cmake --build "$out" --target "$name" InstallerTests --parallel "${CMAKE_BUILD_PARALLEL_LEVEL:-2}"
ctest --test-dir "$out" --output-on-failure
if [[ ${2:-} != --appimage ]]; then
    exit 0
fi

[[ $(uname -m) == x86_64 ]] || { echo "AppImage benötigt x86_64." >&2; exit 1; }
tools="$PWD/out/linux/tools"
mkdir -p "$tools"
fetch() {
    local tool=$1 version=$2 digest=$3 file="$1-x86_64.AppImage"
    if [[ ! -f "$tools/$file" ]]; then
        curl --fail --location --retry 3 --output "$tools/$file.part" \
            "https://github.com/linuxdeploy/$tool/releases/download/$version/$file"
        mv "$tools/$file.part" "$tools/$file"
    fi
    echo "$digest  $tools/$file" | sha256sum --check
    chmod +x "$tools/$file"
}
fetch linuxdeploy 1-alpha-20251107-1 c20cd71e3a4e3b80c3483cef793cda3f4e990aca14014d23c544ca3ce1270b4d
fetch linuxdeploy-plugin-qt 1-alpha-20250213-1 15106be885c1c48a021198e7e1e9a48ce9d02a86dd0a1848f00bdbf3c1c92724

stage=$(mktemp -d "$out/package.XXXXXXXX")
trap 'rm -rf -- "$stage"' EXIT
export PATH="$tools:$PATH" APPIMAGE_EXTRACT_AND_RUN=1
export QMAKE
QMAKE=$(command -v qmake6)
export OUTPUT="$stage/$name-x86_64.AppImage"
export EXTRA_QT_PLUGINS="tls"
# Die ICO enthält mehrere PNGs. Das 256er-Symbol unverändert aus dem Verzeichnis der ICO lesen.
perl -0777 -e '
    my $ico = <>;
    my $count = unpack("x4 v", $ico);
    for my $i (0 .. $count - 1) {
        my ($depth, $length, $offset) = unpack("x6 v V V", substr($ico, 6 + 16 * $i, 16));
        my $png = substr($ico, $offset, $length);
        next unless $depth == 32 && $png =~ /^\x89PNG/ && length($png) == $length;
        my ($w, $h) = unpack("x16 N N", $png);
        if ($w == 256 && $h == 256) { print $png; exit 0 }
    }
    die "Kein 256x256-PNG im Programmsymbol gefunden\n";
' res/HeizkalenderInstallation.ico > "$stage/$name.png"
linuxdeploy-x86_64.AppImage --appdir "$stage/AppDir" --executable "$out/$name" \
    --desktop-file "$name.desktop" --icon-file "$stage/$name.png" --plugin qt --output appimage
chmod +x "$OUTPUT"
# Die Skripte bleiben neben dem AppImage austauschbar. tar erhält das Ausführungsrecht.
cp ../Skripte/*.hsc "$stage/"
cp ../LICENSE "$stage/"
cd "$stage"
tar -czf "$out/$name-Linux-x86_64.tar.gz" "$name-x86_64.AppImage" ./*.hsc LICENSE
