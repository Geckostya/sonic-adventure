"""write src/player/pins/NAME.inc, the fingerprints of a character's sweep of
requests and situations, from what the test now gives: pins.py NAME...
run it after t.sh built the test, and only when the change was meant"""

import pathlib
import re
import subprocess
import sys

HERE = pathlib.Path(__file__).resolve()
ROOT = HERE.parents[4]
TEST = "requests_and_situations_keep_their_fingerprints"

for name in sys.argv[1:]:
    path = ROOT / f"engine/tests/game/src/player/pins/{name}.inc"
    text = ["/* written by handoff/pins.py: request 0 is none, then each "
            "request, then\n * each situation */\n"]
    for game, line in (("us", "#ifdef SA_US\n"), ("jp", "#else\n")):
        exe = ROOT / f"build/game-tests/plain/{game}/tests/src/player/{name}/test.exe"
        out = subprocess.run([str(exe), TEST], capture_output=True, text=True,
                             env=None, check=False).stdout
        if not re.search(r"entries \d+", out):
            print(name, game, "matches its pins already")
            size = requests = 0
        else:
            size = int(re.search(r"entries (\d+)", out).group(1))
            requests = int(re.search(r"requests (\d+)", out).group(1))
        pins = [0] * size
        for kind, at, got in re.findall(
                r"(request|situation) (\d+): (0x[0-9a-f]+), pinned", out):
            pins[int(at) + (requests if kind == "situation" else 0)] = int(got, 16)
        old = path.read_text() if path.exists() else ""
        blocks = re.findall(r"#(?:ifdef SA_US|else)\n(.*?)(?=#)", old, re.S)
        if len(blocks) == 2:
            was = [int(x, 16) for x in re.findall(r"0x[0-9a-f]+", blocks[game == "jp"])]
            pins += [0] * (len(was) - size)
            size = len(pins)
            pins = [p or (was[i] if i < len(was) else 0) for i, p in enumerate(pins)]
        text.append(line)
        for i in range(0, size, 5):
            text.append("    " + ", ".join(f"0x{p:08x}" for p in pins[i:i + 5]) + ",\n")
    text.append("#endif\n")
    path.write_text("".join(text), newline="\n")
    print(path.name, "written")
