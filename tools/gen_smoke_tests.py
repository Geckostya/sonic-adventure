"""gen_smoke_tests.py SRC...: write engine/tests/game/src/smoke/<dir>/<name>.c for each source of src/, and
engine/tests/game/modules/smoke/<module>/<name>.c for each of modules/. Each exported function
gets a case: one that takes a task alone runs as a placed root task's step; any other is called once with zeros
(a placed task or its work, a pointer to zeroed room, 0, 1.0F for a float), then every task it made runs. Cases are guarded by the releases
that define the function.

smoke/needs_data.txt names the functions that walk data the disc gives, which the host has none of: their cases read
zeros through a null pointer (fakes/fault.h's fault_zeros). smoke/left_out.txt names those zeros don't do for, which
get no case, and are named in the file's comment. A module's function is named with its source there, as in
stg01/arch_rock.c:arch_rock_init, since modules share names"""
import concurrent.futures, os, re, subprocess, sys
sys.path.insert(0, 'tools')
import game_tests


def listed(path):
    """{function: why} of a list's lines, `name  # why`"""
    found = {}
    for line in open(path, encoding='utf-8'):
        if line.strip() and not line.startswith('#'):
            name, _, why = line.partition('#')
            found[name.strip()] = why.strip()
    return found


needs = listed('engine/tests/game/src/smoke/needs_data.txt')
given = {}
for line in open('engine/tests/game/src/smoke/given.txt', encoding='utf-8'):
    if line.strip() and not line.startswith('#'):
        cells = [cell.strip() for cell in line.split('|')]
        given[cells[0]] = cells[1:]
left_out = listed('engine/tests/game/src/smoke/left_out.txt')
# a count or a number of steps, which callers never give as 0
COUNTS = re.compile(r'(^|_)(steps|count|frames|time|length|duration|divisions|scale|number_of\w*)$')
# a table that casts an object's address to Sint32, which the host's 64-bit address doesn't fit: SDK headers first,
# then the game's Sint32 made 64 bits wide
WIDE = re.compile(r'\(Sint32\)\s*(\(?&|\(?\w*object\b)')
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
        found[name] = (ret.strip(), re.sub(r'\bregister ', '', ' '.join(params.split())))
    return found


def argument(param):
    param = param.strip()
    if param in ('', 'void', '...'):
        return None
    if re.match(r'(const )?struct task \*(?!\*)', param):
        return 'smoke_placed(smoke_idle)'
    if re.match(r'(const )?struct task_work \*(?!\*)', param):
        return 'smoke_placed(smoke_idle)->work'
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
    return '1' if COUNTS.search(words[-1]) else '0'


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


def call(name, ret, params, zeros, gift):
    arguments, before = gift
    before = '    %s\n' % before if before else ''
    zeros = '    fault_zeros = 1;\n' if zeros else ''
    if ret == 'void' and re.fullmatch(r'struct task \*\s*\w*', params):
        return zeros + '    smoke_run(%s, 60);\n' % name
    args = [a for a in (argument(p) for p in split(params)) if a is not None]
    return (zeros + '    smoke_boot();\n' + before
            + '    %s(%s);\n    smoke_frames(60);\n' % (name, arguments or ', '.join(args)))


def names_of(src):
    return src, defined(src, 'jp'), defined(src, 'us')


with concurrent.futures.ThreadPoolExecutor() as pool:
    sources = list(pool.map(names_of, sys.argv[1:]))
for src, jp, us in sources:
    part, rel = src.split('/', 1)
    every = list(dict.fromkeys(list(jp) + list(us)))
    key = (lambda n: n) if part == 'src' else (lambda n: '%s:%s' % (rel, n))
    names = [n for n in every if key(n) not in left_out]
    left = [n for n in every if key(n) in left_out]
    path = 'engine/tests/game/' + ('src/smoke/' if part == 'src' else 'modules/smoke/') + rel
    if not names:
        if os.path.exists(path):
            os.remove(path)
        print(path, 0, 'left', len(left))
        continue
    out = '/* %s smoke: each exported function, a task function as a placed\n * root step, any other called with zeros, then its tasks run */\n' % src
    if left:
        out += '/* left out, as they walk the disc\'s data (smoke/left_out.txt): %s */\n' % ', '.join(left)
    out += '#include "check.h"\n\n'
    if WIDE.search(open(src, encoding='utf-8').read()):
        out += '#include "src/smoke/wide.h"\n\n'
    # a tag camera.h uses for another type, which the source doesn't include but smoke.h does
    tags = re.findall(r'^(?:enum|struct|union) (camera_mode|camera_vars) \{', open(src, encoding='utf-8').read(), re.M)
    out += ''.join('#define %s own_%s\n' % (tag, tag) for tag in tags)
    out += '#include "%s"\n' % rel
    out += ''.join('#undef %s\n' % tag for tag in tags)
    for companion in COMPANIONS.get(rel.split('/')[0], []):
        if companion != rel:
            out += '#include "%s"\n' % companion
    out += '\n'
    if 'object_add_world' in every:
        out += '#define SMOKE_OWN_ADD_WORLD\n'
    out += '#include "src/smoke/smoke.h"\n'
    if rel in given:
        out += '\n%s\n' % given[rel][0]
    for n in names:
        ret, params = jp.get(n, us.get(n))
        case = '\nTEST(%s_runs)\n{\n%s}\n' % (n, call(n, ret, params, key(n) in needs, given.get(key(n), ('', ''))))
        if n in jp and n not in us:
            case = '\n#ifndef SA_US' + case + '#endif\n'
        elif n in us and n not in jp:
            case = '\n#ifdef SA_US' + case + '#endif\n'
        out += case
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w', encoding='utf-8', newline='\n').write(out)
    print(path, len(names), 'left', len(left))
