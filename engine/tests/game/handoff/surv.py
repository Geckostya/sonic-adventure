import re,sys
src,log=sys.argv[1:3]
L=open(src,encoding='utf-8').read().split('\n')
for l in open(log,encoding='utf-8',errors='replace'):
    m=re.search(r'survived.*?\.c:(\d+)\s+(.*)',l) or re.match(r'\s*\S*\.c:(\d+)\s+(.*)',l)
    if m: print(m.group(1),'['+m.group(2).strip()+']',L[int(m.group(1))-1].strip()[:90])
