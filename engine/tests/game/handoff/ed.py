"""ed.py <<EOF: edit tests by exact replacement, all or none of the script's.

The script on stdin calls r(file, old, new, count=1), file under
engine/tests/game/src/object/, or a path. A count that differs stops it
before anything is written.
"""
import sys

texts = {}


def r(name, old, new, count=1):
    path = name if '/' in name else 'engine/tests/game/src/object/' + name
    text = texts.get(path) or open(path, encoding='utf-8').read()
    if text.count(old) != count:
        sys.exit(f'{path}: {text.count(old)} of {old!r}')
    texts[path] = text.replace(old, new)


exec(sys.stdin.read())
for path, text in texts.items():
    open(path, 'w', encoding='utf-8', newline='\n').write(text)
