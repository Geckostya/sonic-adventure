"""rewrite the pins of each_mode_keeps_its_fingerprint in src/player/NAME.c
from what the built test now gives: modepins.py NAME... run it as pins.py,
only when the change was meant"""

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[4]

for name in sys.argv[1:]:
    path = ROOT / f"engine/tests/game/src/player/{name}.c"
    text = path.read_text()
    for which, game in enumerate(("us", "jp")):
        exe = ROOT / f"build/game-tests/plain/{game}/tests/src/player/{name}/test.exe"
        out = subprocess.run([str(exe), "each_mode_keeps_its_fingerprint"],
                             capture_output=True, text=True, check=False).stdout
        new = {int(m): pin for m, pin in
               re.findall(r"mode (\d+): (0x\w+), pinned", out)}
        starts = [m.start() for m in
                  re.finditer(r"pinned\[MODES - 1\] = ", text)]
        begin = starts[which]
        end = text.index("};", begin)
        pins = re.findall(r"0x[0-9a-f]{8}", text[begin:end])
        pins = iter([new.get(i + 1, pin) for i, pin in enumerate(pins)])
        text = (text[:begin] +
                re.sub(r"0x[0-9a-f]{8}", lambda m: next(pins), text[begin:end]) +
                text[end:])
        print(name, game, len(new), "modes changed")
    path.write_text(text, newline="\n")
