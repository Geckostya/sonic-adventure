# sets PY: Windows' own Python where PATH has one, and python3 elsewhere.
# MSYS2's starts a program some 20 ms at a time, one after another, so the
# runs take two to six times as long with it
export PYTHONUTF8=1
PY=$(type -ap python.exe | grep -v "msys\|/usr/bin/\|/clang64/\|WindowsApps" | head -n1)
PY=${PY:-python3}
