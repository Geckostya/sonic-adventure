"""Find independently checkable sections or fragments in freshly compiled SHC objects.

Uses the verified US reference only to propose placements and check output.
Relocation markers allow signed addends and Dreamcast RAM aliases; candidates
are reconstructed by a real link and no masked comparisons are credited.
A reported object is only a candidate until it also passes the joint link.
"""
import argparse
from collections import Counter,defaultdict
from hashlib import sha256
import csv,json,os,sys
from pathlib import Path
import link
from shc_object import definitions, section_table, references
from us_layout_models import place_split
from us_verify import checked_original, binaries
from config import Config
from us_funcs import Map, listed_functions, assembled_functions
import us_match as matcher

parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('table', type=Path, help='existing recent US function table')
parser.add_argument('proof', type=Path, help='already verified joint link proof')
parser.add_argument('scratch', type=Path, help='new directory under build/')
parser.add_argument('sources', nargs='+')
parser.add_argument('--part', type=int, help='compile one US_PART of a split source')
parser.add_argument('--anchor', action='append', default=[], metavar='SYMBOL=ADDRESS',
                    help='additional independently checked symbol binding')
args=parser.parse_args()
root=args.scratch.resolve().relative_to(Path.cwd().resolve())
if not root.is_relative_to('build') or root == Path('build'):
    parser.error('scratch must be a new directory under build/')
root.mkdir(parents=True)
os.environ.update(US_SCRATCH=root.as_posix(), US_SHC='5.1r03', US_EXTRA='1800')
cmds=matcher.load_commands('1st_read')
raw=checked_original(Path('orig/us/1ST_READ.BIN'), binaries()[0]['1ST_READ.BIN'])
base=0x8c010000
proof=json.loads(args.proof.read_bytes())
known=proof['fixed_external_addresses'] | proof['defined_symbols']
for text in args.anchor:
    name, value=text.split('=',1)
    address=int(value,0)
    if known.setdefault(name,address)!=address:
        parser.error(f'{name}: anchor contradicts joint proof')
nameset=set(args.sources)
rr={}
all_functions=defaultdict(set)
config=Config('1st_read')
version=Map('1st_read')
mapped={}
for addr,n in link.symbols(config):
    target=version.to_us(addr)
    if target is not None:mapped['_'+n]=target

for row in csv.reader(args.table.read_text().splitlines(),delimiter='\t'):
    if not row:continue
    if int(row[4],16) >= base:all_functions['_'+row[1]].add(int(row[4],16))
    if row[0] in nameset:
        rr.setdefault(row[0],[]).append(row)

def best(c, width=2):
    if not c:return
    winner=c.most_common(2)
    if len(winner)==1 or winner[0][1]>=width*winner[1][1]:
        return winner[0][0]

def read_bytes(w,a,n):
    return bytes(w.get(i,0) for i in range(a,a+n))

def solve(src,rows,index):
    d=root/f'r{index:x}'
    d.mkdir()
    if src not in cmds:return 'no saved compiler command'
    if args.part is not None:
        count=int(matcher.per_source().get(src,{}).get('parts',0))
        if not 1<=args.part<=count:return 'invalid US_PART for source'
        os.environ['US_DEFINE']=f',US_PART={args.part}'
        listing=d/'part.lis'
        os.environ['US_FLAGS']=f'-listfile={listing.as_posix()} -show=object'
    obj,err=matcher.compile_us(src,cmds[src])
    if obj is None:return 'compile failed'
    sizes=section_table(obj); k=list(sizes)
    if 'P' not in sizes:return 'no P'
    if args.part is not None:
        funcs=listed_functions(listing)
        if not funcs and obj.with_suffix('.lis').exists():
            funcs=assembled_functions(obj.with_suffix('.lis'))
        funcs=dict(funcs)
        rows=[row for row in rows if row[1] in funcs]
        if not rows:return 'no known functions for this part'
        candidates=Counter(int(row[4],16)-funcs[row[1]] for row in rows)
        begin=best(candidates)
        if begin is None:return ('part position ambiguous',candidates)
        print('part placement',hex(begin),'P size',sizes.get('P'),flush=True)
    else:
        begin=int(rows[0][4],16)
    n=sizes['P'][0]
    total=sum(int(r[3]) for r in rows)
    if n==0 or (n!=total and not args.part):return ('unexpected P',n,total)
    freeze=references(obj); defs=definitions(obj)
    fake={'P':begin}|{s:0x8d000000+i*0x100000 for i,s in enumerate(k) if s!='P'}
    assert all(v[0]<0x100000 for v in sizes.values())
    marker_base=0x91000000
    stride=0x100000
    tags={marker_base+stride*i:s for i,s in enumerate(sorted(freeze))}
    if len(tags)>=0x600:return 'too many symbols for marker range'
    marker=link.define(d/'seed.src',[(a,s[1:]) for a,s in tags.items()],[])
    shape=place_split([obj,marker],sorted((a,[s]) for s,a in fake.items()),d/'shape')
    placed={'P':begin}; anchors={s:known[s] for s in freeze if s in known}
    for sym,(i,off) in defs.items():
        if sym in known and i is not None:
            sec=k[i]; address=known[sym]-off
            if placed.setdefault(sec,address)!=address:return ('known export contradicts',sym)
    # Seed data declarations with unique unchanged windows. Addresses from
    # these or a symbol table nominate placements only; the real link must match.
    for sec in k:
        if sec in placed or sec.startswith('B'):continue
        length=sizes[sec][0]
        if length<32:continue
        buf=read_bytes(shape,fake[sec],length)
        count=Counter()
        for off in range(0,length-31,16):
            chunk=buf[off:off+32]
            if len(set(chunk))<7:continue
            a=raw.find(chunk,0x8c111000-base)
            if a>=0 and (base+a-off)%sizes[sec][1]==0 and raw.find(chunk,a+1)<0:
                count[base+a-off]+=1
        candidate=best(count,4)
        if candidate is not None and count[candidate]>=3:placed[sec]=candidate
    voted=defaultdict(Counter);bound_votes=defaultdict(Counter);visited=set()
    while placed.keys()-visited:
        sec=next(iter(placed.keys()-visited));visited.add(sec)
        if sec.startswith('B'):continue
        there=placed[sec]-base;n=sizes[sec][0]
        if not 0<=there<=there+n<=len(raw):return ('outside',sec)
        data=read_bytes(shape,fake[sec],n)
        for off in range(0,n-3,4):
            mark=int.from_bytes(data[off:off+4],'little')
            addr=int.from_bytes(raw[there+off:there+off+4],'little')
            if (addr & 0x1f000000)!=0x0c000000 or addr>>29 not in (0,4,5,7):continue
            marker=marker_base+stride*((mark-marker_base+stride//2)//stride)
            if marker in tags and abs(mark-marker)<0x20000:
                bind=addr-(mark-marker)
                if (bind & 0x1f000000)==0x0c000000:
                    bound_votes[tags[marker]][bind]+=1
                continue
            for s in fake:
                if s!='P' and fake[s]<=mark<fake[s]+sizes[s][0]:
                    start=addr-(mark-fake[s])
                    if start>>24==0x8c and start%sizes[s][1]==0:voted[s][start]+=1
                    break
        for sec,c in voted.items():
            value=best(c)
            if sec not in placed and value is not None:placed[sec]=value
    for s,c in bound_votes.items():
        addr=best(c)
        if addr is not None and s not in anchors:anchors[s]=addr
    for sym in freeze-anchors.keys():
        named=all_functions[sym]
        if len(named)==1:anchors[sym]=next(iter(named))
        elif sym in mapped:anchors[sym]=mapped[sym]
    if set(placed)!=set(k) or anchors.keys()!=freeze:
        return ('incomplete',sorted(set(k)-placed.keys()),sorted(freeze-anchors.keys()),placed)
    ext=link.define(d/'ext.src',[(ad,s[1:]) for s,ad in anchors.items()],[])
    out=place_split([obj,ext],sorted((a,[s]) for s,a in placed.items()),d/'linked')
    spans={};full={}
    for s,a in placed.items():
        n=sizes[s][0]
        if n==0 or s.startswith('B'):continue
        built=read_bytes(out,a,n); expected=raw[a-base:a-base+n]
        if len(expected)!=n:return ('wrong image bound',s)
        if built==expected:
            full[s]=sha256(built).hexdigest()
            continue
        i=0;good=[]
        while i<n:
            while i<n and built[i]!=expected[i]:i+=1
            j=i
            while i<n and built[i]==expected[i]:i+=1
            if i-j>=32:good.append([j,i-j,sha256(built[j:i]).hexdigest()])
        if good:spans[s]=good
    new=sum(sizes[s][0] for s in full)+sum(m for ranges in spans.values() for _,m,_ in ranges)
    if new:
        ex={s:at if i is None else placed[k[i]]+at for s,(i,at) in defs.items()}
        sections={s:[a,sizes[s][0]] for s,a in placed.items()}
        candidate=dict(source=src,imports=anchors,exports=ex,sections=sections,stored=full)
        if args.part is not None:candidate['part']=args.part
        if spans:candidate['fragments']=spans
        (d/'obj.json').write_bytes(json.dumps(candidate).encode())
    return ('exact fragments',new,spans.keys(),full.keys())

for i,(src,rows) in enumerate(rr.items()):
    print(src,flush=True)
    try:print(solve(src,rows,i),flush=True)
    except (ValueError,SystemExit) as e:print(str(e),flush=True)

