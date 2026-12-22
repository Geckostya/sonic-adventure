# t.sh [--asan] dir/name ... : format and run tests, briefly
cd /c/Projects/OpenSA/reshaped; export MSYSTEM=CLANG64 PATH=/c/msys64/clang64/bin:/c/msys64/usr/bin:$PATH
. /c/Projects/OpenSA/reshaped/engine/tests/game/handoff/python.sh
A=; [ "$1" = --asan ] && { A=--asan; shift; }
for t in "$@"; do clang-format -i engine/tests/game/modules/$t.c; echo "== $t $A"; "$PY" tools/game_tests.py $A game/modules/$t 2>&1 | grep -E "error|FAIL|passed|ERROR|\.c:[0-9]+: |\.h:[0-9]+: |>>>" | sort -u | cut -c1-300 | head -40; done
