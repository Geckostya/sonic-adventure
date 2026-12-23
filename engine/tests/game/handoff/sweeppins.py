"""rewrite the pins a test keeps inline, in a run's order, from what the built
tests now give: sweeppins.py FILE_STEM... (player_accel, player_edges,
player_collide). run it as pins.py, only when the change was meant. each
printed line reads "...: 0xNEW, pinned 0xOLD"; an old pin found twice in one
test with two new values stops it"""

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parents[4]
BRANCH = re.compile(r"#ifdef SA_US\n(.*?)#else\n(.*?)#endif", re.S)

for name in sys.argv[1:]:
    path = ROOT / f"engine/tests/game/src/player/{name}.c"
    text = path.read_text()
    tests = re.findall(r"^TEST\((\w+)\)", text, re.M)
    for test in tests:
        news = {}
        for game in ("us", "jp"):
            exe = ROOT / f"build/game-tests/plain/{game}/tests/src/player/{name}/test.exe"
            out = subprocess.run([str(exe), test], capture_output=True,
                                 text=True, check=False).stdout
            new = {}
            for got, old in re.findall(r"(0x\w{8}), pinned (0x\w{8})", out):
                if new.setdefault(old, got) != got:
                    sys.exit(f"{test}: {old} has two new values")
            news[game] = new
        if not (news["us"] or news["jp"]):
            continue
        begin = text.index(f"TEST({test})")
        end = text.index("\n}\n", begin)
        body = text[begin:end]

        def swap(piece, new):
            return re.sub(r"0x[0-9a-f]{8}",
                          lambda m: new.get(m.group(), m.group()), piece)

        if BRANCH.search(body):
            body = BRANCH.sub(lambda m: "#ifdef SA_US\n" + swap(m.group(1), news["us"])
                              + "#else\n" + swap(m.group(2), news["jp"]) + "#endif", body)
        elif news["us"] != news["jp"]:
            sys.exit(f"{test}: the releases part, and the test keeps one list")
        else:
            body = swap(body, news["us"])
        text = text[:begin] + body + text[end:]
        print(name, test, len(news["us"]), len(news["jp"]))
    path.write_text(text, newline="\n")
