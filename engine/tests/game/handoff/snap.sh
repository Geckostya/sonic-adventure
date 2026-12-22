#!/bin/bash
# refresh the mutation snapshot, then mutate each named source: snap.sh FILE...
S=/c/Projects/OpenSA/reshaped/build/handoff; mkdir -p $S
R=/c/Projects/OpenSA/reshaped; M=$R/build/m
export MSYSTEM=CLANG64 PATH=/c/msys64/clang64/bin:/c/msys64/usr/bin:$PATH
. /c/Projects/OpenSA/reshaped/engine/tests/game/handoff/python.sh
mkdir -p $M && cd $R || exit 1
tar cf - --exclude=engine/build src engine sdk tools/*.py modules config offsets build/stub | (cd $M && tar xf -)
cd $M || exit 1
for f in "$@"; do
"$PY" tools/game_mutate.py -j 12 src/$f.c > $S/m2_$(echo $f | tr / _).txt 2>&1
done
