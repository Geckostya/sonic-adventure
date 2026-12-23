# run module tests and show each failure's first lines
H=/c/Projects/OpenSA/reshaped/engine/tests/game/handoff; S=/c/Projects/OpenSA/reshaped/build/handoff; mkdir -p $S
bash $H/tm.sh "$@"
for t in "$@"; do E=build/game-tests/plain/us/tests/modules/$t/test.exe; [ -f $E ] && for c in $($E --list | tr -d "\r"); do $E $c >$S/o 2>&1 || head -2 $S/o; done; done
