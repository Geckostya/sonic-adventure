"""which of a character's surviving mutants lie on lines its test never runs,
and the longest runs of such lines: unrun.py NAME, after
game_tests.py --coverage game/src/player/NAME"""

import json
import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[4]
name = sys.argv[1]
cov = ROOT / "build/game-tests/coverage"
data = json.loads(subprocess.run(
    ["llvm-cov", "export", str(cov / f"us/tests/src/player/{name}/test.exe"),
     "-instr-profile", str(cov / "merged.profdata")],
    capture_output=True, check=True).stdout)
file = next(f for d in data["data"] for f in d["files"]
            if f["filename"].replace("\\", "/").endswith(f"/src/player/{name}.c")
            and "/tests/" not in f["filename"].replace("\\", "/"))
source = (ROOT / f"src/player/{name}.c").read_text(errors="replace").split("\n")
counts, now, segments = {}, None, file["segments"]
at = 0
for number in range(1, len(source) + 1):
    best = now
    while at < len(segments) and segments[at][0] == number:
        now = segments[at][2] if segments[at][3] else None
        best = max(x for x in (best, now, -1) if x is not None)
        at += 1
    counts[number] = best
log = ROOT / f"engine/tests/game/handoff/mutants/player_{name}_sample.txt"
unrun = run = 0
for line in log.read_text().split("\n"):
    found = re.match(r"survived\s+\S+:(\d+)\s+(.*)", line)
    if found:
        number = int(found.group(1))
        dead = counts[number] == 0
        unrun += dead
        run += not dead
        print("unrun" if dead else "run  ", number, found.group(2), "|", source[number - 1].strip())
print(name, "survivors on unrun lines", unrun, "on run lines", run)
start = None
gaps = []
for number in range(1, len(source) + 2):
    if counts.get(number) == 0:
        start = start or number
    elif start:
        gaps.append((number - start, start, number - 1))
        start = None
print("unrun lines", sum(g[0] for g in gaps), "longest:")
for size, first, last in sorted(gaps, reverse=True)[:45]:
    print(size, f"{first}-{last}", source[first - 1].strip()[:90])
