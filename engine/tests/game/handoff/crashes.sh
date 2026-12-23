# crashes.sh NAME [us|jp]: the runs of a character's built sweep that crash,
# by request and situation with their modes, and the lines they crash on
S=build/handoff/sweep_$1.txt
E=build/game-tests/plain/${2:-us}/tests/src/player/$1/test.exe
SWEEP_TRACE=1 timeout 200 $E requests_and_situations_keep_their_fingerprints 2>&1 | head -200000 >$S
grep -c crashes $S; tail -1 $S | cut -c1-200
grep crashes $S | awk '{k="request "$4" situation "$6; if(index(m[k]" "," "$2" ")==0) m[k]=m[k]" "$2} END{for(k in m) print k":"m[k]}' | cut -c1-200
grep -a broke $S | awk '{print "broke: mode",$2,"situation",$6}' | sort | uniq -c
B=$(llvm-objdump -p $E | awk '/ImageBase/{print $2}')
grep -a "crash at" $S | awk '{print $3}' | sort | uniq -c | sort -rn | head -5 | while read n a; do
    echo "$n: $(python3 -c "print(hex(0x$B+0x$a))" | xargs llvm-symbolizer -e $E -i | tr '\n' ' ')"
done
