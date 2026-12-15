#!/bin/sh
# A quick JP check for a few changed sources, between full builds.
#   tools/jp_quick.sh snapshot      keep the per-source .bin files of a build
#                                   that matched SHA256SUMS in build/jpref
#   tools/jp_quick.sh SOURCE.c ...  rebuild those sources' .bin files and
#                                   compare them with the snapshot
# Run it under MSYS2 CLANG64 like make. A full make still checks the data
# and the whole image; this only says no changed source's code moved.
set -e
if [ "$1" = snapshot ]; then
    rm -rf build/jpref && mkdir -p build/jpref
    (cd build && find 1st_read stub/1st_read -name '*.bin' | tar cf - -T -) |
        (cd build/jpref && tar xf -)
    echo "snapshot: $(find build/jpref -name '*.bin' | wc -l) files"
    exit 0
fi
targets=
for src in "$@"; do
    stem=${src%.c}
    for t in build/1st_read/$stem.bin build/stub/1st_read/$stem.bin; do
        [ -f "build/jpref/${t#build/}" ] && targets="$targets $t"
    done
done
[ -n "$targets" ] || { echo "jp_quick: no snapshot for $*"; exit 1; }
make -k -j6 $targets >/dev/null
bad=0
for t in $targets; do
    if cmp -s "$t" "build/jpref/${t#build/}"; then
        echo "  same   $t"
    else
        echo "  DIFFER $t"; bad=1
    fi
done
exit $bad
