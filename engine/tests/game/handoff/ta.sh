# ta.sh DIR/NAME ... : format module tests and run them in all three builds
cd /c/Projects/OpenSA/reshaped; export MSYSTEM=CLANG64 PATH=/c/msys64/clang64/bin:/c/msys64/usr/bin:$PATH
. engine/tests/game/handoff/python.sh
P=
for t in "$@"; do clang-format -i engine/tests/game/modules/$t.c; P="$P game/modules/$t"; done
for m in "" --m32 --asan; do
    echo "== ${m:-plain}"
    "$PY" tools/game_tests.py $m $P 2>&1 | grep -E "error|FAIL  us|passed|\.[ch]:[0-9]+: |>>>" | sort -u | cut -c1-250 | head -30
done
