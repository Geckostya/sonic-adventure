import re,collections,sys
S='/c/Projects/OpenSA/reshaped/build/handoff/'
c=collections.Counter(); ex=collections.defaultdict(list)
for l in open(S+'faults.tsv'):
    f=l.rstrip('\n').split('\t')
    if len(f)<6: continue
    rel,name,x,loc,_,code=f[:6]
    m=re.search(r'\[(\w+) (\w+)\]',loc)
    if m:
        a=int(m[2],16); k=m[1]+(' null' if a<0x10000 else ' wild')
    else: k='other '+x
    c[k]+=1; ex[k].append((rel,name,loc,code))
print(c)
for k in ex:
    if k in('read null','called null'): continue
    seen=set()
    for r,n,l,co in ex[k]:
        if n in seen: continue
        seen.add(n); print(k,'|',n,'|',l,'|',co[:110])
