# faults.py LOG: for each failing smoke case, rel:function, exit, where its fault lands and that line's code
import re,sys,subprocess,collections
from pathlib import Path
R=Path('/c/Projects/OpenSA/reshaped')
log=open(sys.argv[1],errors='replace').read()
items=[]
for block in re.split(r'^FAIL  ',log,flags=re.M)[1:]:
    head,_,body=block.partition('\n')
    m=re.match(r'(\w+):(\S+)::(\w+) \(exit (-?\d+)\)',head)
    if not m:
        print('BUILD',head); continue
    f=re.findall(r'fault at \+0x(\w+): (\w+)[\w ]* 0x(\w+)',body)
    items.append((m[1],m[2],m[3],m[4],f[-1] if f else None,body.strip().split('\n')[0]))
by=collections.defaultdict(list)
for it in items:
    if it[4]: by[(it[0],it[1])].append(it)
where={}
for (rel,t),its in by.items():
    exe=R/'build/game-tests/plain'/rel/'tests'/t/'test.exe'
    out=subprocess.run(['llvm-symbolizer','--obj='+str(exe),'--no-inlines','-f',*[hex(0x140000000+int(i[4][0],16)) for i in its]],capture_output=True,text=True).stdout
    for it,b in zip(its,out.strip().split('\n\n')):
        l=b.split('\n'); where[it[:3]]=(l[0],l[1] if len(l)>1 else '?')
for it in items:
    w=where.get(it[:3]); code=''
    loc=it[5]
    if w:
        m=re.match(r'(.*):(\d+):(\d+)$',w[1]); loc='?'
        if m:
            p=m[1].replace('\\','/'); p=re.sub(r'^.*/reshaped/','',p)
            try: code=(R/p).read_text(errors='replace').split('\n')[int(m[2])-1].strip()
            except Exception: pass
            loc=f'{p}:{m[2]}'
        loc+=f' [{it[4][1]} {it[4][2]}] in {w[0]}'
    print(it[0],it[1]+'.c:'+re.sub('_runs$','',it[2]),'x'+it[3],loc,'|',code,sep='\t')
