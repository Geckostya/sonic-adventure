# print a module's code without its includes and its disc data
import re,sys
for f in sys.argv[1:]:
    s=open(f,encoding='utf8').read()
    s=re.sub(r'^#include.*\n','',s,flags=re.M)
    s=re.sub(r'^(static |const )*\w+ \w+(\[[^\]]*\])? = \{\n\};\n+','',s,flags=re.M)
    print('=====',f); print(re.sub(r'\n{3,}','\n\n',s))
