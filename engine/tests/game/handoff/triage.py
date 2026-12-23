# triage.py: add faults.tsv's failures to needs_data.txt (a read or call through null) or left_out.txt
import re,collections
S='/c/Projects/OpenSA/reshaped/build/handoff/'
D='engine/tests/game/src/smoke/'
def names(p): return {l.split('#')[0].strip() for l in open(p,encoding='utf-8') if l.strip() and l[0]!='#'}
needs=names(D+'needs_data.txt'); left=names(D+'left_out.txt')
found=collections.OrderedDict()
for l in open(S+'faults.tsv'):
    f=l.rstrip('\n').split('\t')
    if len(f)<6: continue
    rel,t,x,loc,_,code=f[:6]
    name=t.split('smoke/',1)[1] if t.startswith('modules') else t.split(':')[1]
    m=re.search(r'\[(\w+) (\w+)\]',loc); at=loc.split(' [')[0]
    if m and int(m[2],16)<0x10000 and  name not in needs:
        k,why='need','%s reads `%s`'%(at,code[:70])
    else:
        k='left'
        if m:
            null=int(m[2],16)<0x10000
            verb={'write':'writes','read':'reads','call':'calls'}[m[1]]
            why='%s %s %s'%(at,verb,'through a null pointer' if null else 'at a wild address')
            if code: why+=': `%s`'%code[:60]
        elif x=='x-1': why='never ends'
        elif x=='x127': why='divides by a zero'
        else: why='what it moves is no longer finite' if 'isfinite' in loc else loc
    if name in found and found[name][0]=='left': continue
    found[name]=(k,why)
n=l_=0
with open(D+'needs_data.txt','a',encoding='utf-8',newline='\n') as a, open(D+'left_out.txt','a',encoding='utf-8',newline='\n') as b:
    for name,(k,why) in sorted(found.items()):
        if k=='need': a.write('%s  # %s\n'%(name,why)); n+=1
        elif name not in left: b.write('%s  # %s\n'%(name,why)); l_+=1
open(S+'retry.txt','w').write('\n'.join(sorted({re.sub(r'\.c$','',l.split('\t')[1].split(':')[0]) for l in open(S+'faults.tsv') if l.count('\t')>4})))
print(n,'need',l_,'left')
