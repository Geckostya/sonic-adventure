"""gen_smoke_tests.py SRC...: write engine/tests/game/src/smoke/<dir>/<name>.c for each source. Each exported function
gets a case: one that takes a task alone runs as a placed root task's step; any other is called once with zeros
(a placed task or its work, a pointer to zeroed room, 0, 1.0F for a float), then every task it made runs. Cases are guarded by the releases
that define the function. Functions smoke/needs_data.txt names are left out, and named in the file's comment"""
import os, re, subprocess, sys
sys.path.insert(0, 'tools')
import game_tests
needs = {}
for line in open('engine/tests/game/src/smoke/needs_data.txt', encoding='utf-8'):
    if line.strip() and not line.startswith('#'):
        name, _, why = line.partition('#')
        needs[name.strip()] = why.strip()
DEFINITION = re.compile(r'^(?!static\b|typedef\b|struct\b[^(]*\{|union\b|enum\b)([A-Za-z_][\w \*]*?[\s\*])([A-Za-z_]\w*)\(([^;{}()]*(?:\([^()]*\)[^;{}()]*)*)\)\s*\{',
                        re.M)
NEVER = {'main'}
# sources a directory's others lean on, included beside each: the records they allocate
COMPANIONS = {'enemy': ['enemy/enemy.c']}


def defined(src, release):
    flags = [f for f in game_tests.GAME_FLAGS if f not in ('-g',)]
    out = subprocess.run(['clang', '-E', '-P', *flags, *game_tests.RELEASES[release], src],
                         capture_output=True, text=True).stdout
    found = {}
    for ret, name, params in DEFINITION.findall(out):
        if name in NEVER or ret.strip() in ('return', 'else', 'do'):
            continue
        found[name] = (ret.strip(), ' '.join(params.split()))
    return found


def argument(param):
    param = param.strip()
    if param in ('', 'void', '...'):
        return None
    if re.match(r'(const )?struct task \*(?!\*)', param):
        return 'smoke_task(smoke_idle)'
    if re.match(r'(const )?struct task_work \*(?!\*)', param):
        return 'smoke_task(smoke_idle)->work'
    if '(*' in param:
        return '(void *)smoke_noop'
    if '*' in param or '[' in param:
        return '(void *)&smoke_zeros'
    words = param.split()
    kind = ' '.join(words[:-1]) if len(words) > 1 else words[0]
    if kind in ('Float', 'float', 'double', 'const Float', 'const float'):
        return '1.0F'
    if kind.startswith('struct ') or kind in ('NJS_POINT3', 'NJS_VECTOR', 'NJS_POINT2', 'NJS_ARGB', 'NJS_BGRA'):
        return '(%s){0}' % kind.replace('const ', '')
    return '0'


def split(params):
    parts, depth, start = [], 0, 0
    for i, c in enumerate(params):
        depth += c == '('
        depth -= c == ')'
        if c == ',' and depth == 0:
            parts.append(params[start:i])
            start = i + 1
    parts.append(params[start:])
    return parts


def call(name, ret, params):
    if ret == 'void' and re.fullmatch(r'struct task \*\s*\w*', params):
        return '    smoke_run(%s, 60);\n' % name
    args = [a for a in (argument(p) for p in split(params)) if a is not None]
    return '    smoke_boot();\n    %s(%s);\n    smoke_frames(60);\n' % (name, ', '.join(args))


for src in sys.argv[1:]:
    rel = src.split('src/', 1)[1]
    jp, us = defined(src, 'jp'), defined(src, 'us')
    every = list(dict.fromkeys(list(jp) + list(us)))
    names = [n for n in every if n not in needs]
    left = [n for n in every if n in needs]
    path = 'engine/tests/game/src/smoke/' + rel
    if not names:
        if os.path.exists(path):
            os.remove(path)
        print(path, 0, 'left', len(left))
        continue
    out = '/* src/%s smoke: each exported function, a task function as a placed\n * root step, any other called with zeros, then its tasks run */\n' % rel
    if left:
        out += '/* left out, as they walk the disc\'s data (smoke/needs_data.txt): %s */\n' % ', '.join(left)
    out += '#include "check.h"\n\n#include "%s"\n' % rel
    for companion in COMPANIONS.get(rel.split('/')[0], []):
        if companion != rel:
            out += '#include "%s"\n' % companion
    out += '\n#include "src/smoke/smoke.h"\n'
    for n in names:
        ret, params = jp.get(n, us.get(n))
        case = '\nTEST(%s_runs)\n{\n%s}\n' % (n, call(n, ret, params))
        if n in jp and n not in us:
            case = '\n#ifndef SA_US' + case + '#endif\n'
        elif n in us and n not in jp:
            case = '\n#ifdef SA_US' + case + '#endif\n'
        out += case
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8', newline='\n').write(out)
    print(path, len(names), 'left', len(left))
