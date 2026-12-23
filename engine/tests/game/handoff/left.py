# modules with no detailed test, by their code lines without comments
import pathlib,re
root=pathlib.Path('modules'); t=pathlib.Path('engine/tests/game/modules'); rows=[]
texts={}
for p in t.rglob('*.c'):
    if 'smoke' in p.parts: continue
    for m in re.findall(r'#include "([^"]+\.c)"',p.read_text(encoding='utf-8')): texts[m.lower()]=1
for p in root.rglob('*.c'):
    rel=p.relative_to(root).as_posix()
    if rel.lower() in texts: continue
    s=re.sub(r'/\*.*?\*/','',p.read_text(encoding='utf-8',errors='replace'),flags=re.S)
    n=len(re.findall(r'\b(if|case|for|while)\b|\?',s))
    f=len(re.findall(r'^[a-zA-Z][^;=]*\)\n\{',s,flags=re.M))
    if f: rows.append((n,f,rel))
rows.sort(reverse=True)
print(len(rows),sum(r[0] for r in rows))
for r in rows[:70]: print(*r)
import collections
c=collections.Counter()
for n,f,r in rows: c[r.split('/')[0]]+=n
print(c)
