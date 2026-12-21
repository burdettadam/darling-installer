#!/bin/sh
# Linux host regression with the same mkbom writer as the guest.
set -eu
root=${DARLING_ROOT:-$(CDPATH= cd -- "$(dirname "$0")/../../../.." && pwd)}
infra="$root/src/installer-infrastructure"
bomutils="$root/src/external/bomutils/src"
cd "$(dirname "$0")/../src"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/root/bin"
touch "$work/root/bin/tool"
chmod 0755 "$work/root/bin/tool"
ln -s tool "$work/root/bin/alias"
i=1
while [ "$i" -le 360 ]; do
    mkdir "$work/root/d$i"
    touch "$work/root/d$i/record"
    i=$((i + 1))
done
"${MKBOM:-mkbom}" "$work/root" "$work/test.bom"
"${CXX:-c++}" -std=c++11 -I. -I"$infra" -I"$bomutils" ../tests/receipt-lookup.cpp \
    "$infra/InstallerBomAdapter.cpp" "$bomutils/BomReader.cpp" archive/FileReader.cpp -o "$work/check"
"$work/check" "$work/test.bom"

