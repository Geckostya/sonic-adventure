"""mark survivors as equivalent: eq.py src/x/y.c mutants/x_y.txt "title" < lines of
LINE[,LINE...] <tab or two spaces> A -> B <two spaces> why
each must be a survivor of the log. appends to ../equivalent.txt"""
import os, re, subprocess, sys
here = os.path.dirname(os.path.abspath(__file__))
src, log, title = sys.argv[1:4]
out = subprocess.run([sys.executable, here + '/surv.py', src, log], capture_output=True, text=True, encoding='utf-8').stdout
have = {(int(m[1]), m[2]) for m in re.finditer(r'^(\d+) \[(.+?)\] ', out, re.M)}
new = []
for line in sys.stdin.read().strip().split('\n'):
    lines, change, why = re.split(r'\s{2,}', line.strip(), maxsplit=2)
    for n in lines.split(','):
        for c in change.split(' ; '):
            if (int(n), c) not in have:
                print('not a survivor:', n, c)
            new.append((int(n), c, why))
q = here + '/../equivalent.txt'
e = open(q, encoding='utf-8').read().rstrip('\n')
e += f'\n\n# {src}: {title}\n' + ''.join(f'{src}:{n}  {c}  # {w}\n' for n, c, w in sorted(new))
open(q, 'w', encoding='utf-8', newline='\n').write(e)
