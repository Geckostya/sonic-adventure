#!/usr/bin/env python3
"""Mutation testing for the game's functional tests: how many small faults in a source its test catches.

For each test under engine/tests/game, the tool takes each game source the test includes whole and makes mutants of
its functions' code, one change each: a comparison's operator (< to <=, == to !=, ...), an arithmetic, bitwise or
logical operator (+ to -, & to |, && to ||), a logical not dropped, or an integer constant plus one. It builds the
test with each mutant ahead of the game's source, as tools/game_tests.py builds it, and runs every case. A mutant is
killed where a case fails or crashes, survives where every case passes, and doesn't count where it doesn't build. A
survivor runs again built with AddressSanitizer, which kills one that reads or writes out of bounds.

    python3 tools/game_mutate.py [-j N] [--max N] [--lines A-B] [--all] TEST ...

A test that includes its own source, src/enemy/sai.c for tests/game/src/enemy/sai.c, mutates that one alone. --all
takes the others it includes too, such as the helpers another test covers.

It prints each survivor by file, line and change, and the score, killed over killed and survived. Code in a
`#ifdef NONMATCHING` block's matching arm, or under `#ifdef DREAMCAST`, isn't mutated: the host never compiles it.

Each test first runs with its sources unchanged, all its cases in one process, which is quick. Where that fails, a
case leans on the fresh state a process starts with, and each mutant runs each case in a process of its own, as
tools/game_tests.py runs them. Where that fails too, every mutant would count as killed: the tool gives that test no
score.

A test with no source of its own, src/stage/action.c, that includes a source its directory's other test owns,
stage/stage.c, helps that one: a survivor of the owner's test runs under each such helper too, and one kills it.

A mutant no test can kill, since it doesn't change what the code does, is listed in engine/tests/game/equivalent.txt
as `path:line  change  # why`, one a line. Those count apart, as equivalent, and not in the score.
"""

import argparse
import concurrent.futures
import random
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'engine/tools'))
import game_tests  # noqa: E402
import marks  # noqa: E402

ROOT = game_tests.ROOT
EQUIVALENT = ROOT / 'engine/tests/game/equivalent.txt'


def equivalent_mutants():
    """{(path, line, change)} for the mutants equivalent.txt lists"""
    found = set()
    if not EQUIVALENT.exists():
        return found
    for entry in EQUIVALENT.read_text().splitlines():
        entry = entry.split('#', 1)[0].strip()
        if not entry:
            continue
        where, change = entry.split(None, 1)
        path, line = where.rsplit(':', 1)
        found.add((path, int(line), ' '.join(change.split())))
    return found
TOKEN = re.compile(r'''
    (?P<comment>/\*.*?\*/|//[^\n]*)
  | (?P<string>"(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')
  | (?P<number>0[xX][0-9a-fA-F]+[uUlL]*|\d+\.\d*(?:[eE][-+]?\d+)?[fFlL]?|\d*\.\d+(?:[eE][-+]?\d+)?[fFlL]?|\d+[uUlL]*)
  | (?P<name>[A-Za-z_]\w*)
  | (?P<op>->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|[-+*/%<>=!&|^~?:;,.(){}\[\]])
  | (?P<space>\s+)
  | (?P<other>.)
''', re.S | re.X)

SWAPS = {'<': '<=', '<=': '<', '>': '>=', '>=': '>', '==': '!=', '!=': '==', '&&': '||', '||': '&&',
         '+': '-', '-': '+', '*': '/', '/': '*', '&': '|', '|': '&', '^': '&', '<<': '>>', '>>': '<<',
         '+=': '-=', '-=': '+=', '|=': '&=', '&=': '|='}
# what a binary operator follows: an operand's end
OPERAND_END = {'name', 'number', 'string'}


def preprocessor_lines(text):
    """{line number: active} for the lines the host compiles: the matching arm of `#ifdef NONMATCHING` is inactive,
    as are the first arm of `#ifdef DREAMCAST`, which no host defines, and of `#if 0`, which engine/tools/marks.py's
    CONSOLE guards become, and every directive's own line"""
    inactive = set()
    stack = []
    lines = text.split('\n')
    continued = False
    for number, line in enumerate(lines, 1):
        stripped = line.strip()
        if continued or stripped.startswith('#'):
            inactive.add(number)
            continued = line.rstrip().endswith('\\')
            words = stripped.lstrip('#').split()
            if not words:
                continue
            if words[0] in ('if', 'ifdef', 'ifndef'):
                guard = ('nonmatching' if words[0] == 'ifdef' and words[1:2] == ['NONMATCHING']
                         else 'zero' if words == ['if', '0'] or (words[0] == 'ifdef' and words[1:2] == ['DREAMCAST'])
                         else None)
                stack.append([guard, 'port'])
            elif words[0] == 'else' and stack:
                stack[-1][1] = 'else'
            elif words[0] == 'endif' and stack:
                stack.pop()
            continue
        if any((guard == 'nonmatching' and arm == 'else') or (guard == 'zero' and arm == 'port')
               for guard, arm in stack):
            inactive.add(number)
    return inactive


def mutants(text, path=None):
    """(offset, length, replacement, description) for each mutant of text's function bodies. path, the source's
    relative to the tree, takes CONSOLE's guards at their matching side, as the host does"""
    lines = text
    if path in marks.CONSOLE:
        lines = marks.console(path, text)
    inactive = preprocessor_lines(lines)
    found = []
    depth = 0
    in_function = False
    previous = None  # the last significant token's kind and text
    line = 1
    for match in TOKEN.finditer(text):
        kind = match.lastgroup
        value = match.group()
        start = match.start()
        here = line
        line += value.count('\n')
        if kind in ('space', 'comment'):
            continue
        if here in inactive:
            previous = (kind, value)
            continue
        if kind == 'op' and value == '{':
            if depth == 0 and previous == ('op', ')'):
                in_function = True
            depth += 1
        elif kind == 'op' and value == '}':
            depth -= 1
            if depth == 0:
                in_function = False
        elif in_function:
            binary = previous is not None and (previous[0] in OPERAND_END or previous[1] in (')', ']'))
            if kind == 'op' and value in SWAPS:
                if value in ('+', '-', '*', '&') and not binary:
                    pass  # unary minus, a dereference or an address
                else:
                    found.append((start, len(value), SWAPS[value], here, f'{value} -> {SWAPS[value]}'))
            elif kind == 'op' and value == '!':
                found.append((start, 1, '', here, 'drop !'))
            elif kind == 'number' and re.fullmatch(r'(0[xX][0-9a-fA-F]+|\d+)[uUlL]*', value):
                digits = re.match(r'0[xX][0-9a-fA-F]+|\d+', value).group()
                number = int(digits, 0) if digits.lower().startswith('0x') else int(digits)
                replacement = (hex(number + 1) if digits.lower().startswith('0x') else str(number + 1))
                found.append((start, len(digits), replacement, here, f'{value} -> {replacement}'))
        previous = (kind, value)
    return found


def included_sources(test):
    """the game's sources the test includes whole"""
    sources = []
    for name in re.findall(r'^\s*#\s*include\s+["<]([^">]+\.c)[">]', test.read_text(), re.M):
        for base in ('src', 'modules'):
            path = ROOT / base / name
            if path.exists():
                sources.append(path)
                break
    return sources


def try_mutant(test, source, mutant, archive, hosts, scratch, apart=False, timeout=60):
    offset, length, replacement, line, change = mutant
    text = source.read_text()
    mutated = text[:offset] + replacement + text[offset + length:]
    with tempfile.TemporaryDirectory(dir=scratch) as directory:
        directory = Path(directory)
        shadow = directory / 'shadow'
        base = 'src' if source.is_relative_to(ROOT / 'src') else 'modules'
        target = shadow / source.relative_to(ROOT / base)
        target.parent.mkdir(parents=True)
        target.write_text(mutated)
        built = False
        # plain first, then a survivor again under AddressSanitizer, which kills a mutant that only reads or
        # writes out of bounds
        for asan in (False, True):
            if asan and not built:
                break
            for release in game_tests.RELEASES:
                try:
                    program = game_tests.build(test, False, archive, hosts, shadow=shadow,
                                               directory=directory / (release + ('-asan' if asan else '')),
                                               release=release, asan=asan)
                except Exception:
                    if not asan:
                        # a mutant that breaks either release's build is no program at all, though the other
                        # release, without the code, builds
                        return 'invalid', line, change
                    continue
                built = True
                if not apart:
                    try:
                        result = subprocess.run([str(program)], capture_output=True, timeout=timeout)
                    except subprocess.TimeoutExpired:
                        return 'killed', line, change
                    if result.returncode and result.returncode != game_tests.SKIPPED:
                        return 'killed', line, change
                    continue
                # each case in a process of its own, as game_tests.py runs them: a case may lean on the fresh
                # state a process starts with
                try:
                    listed = subprocess.run([str(program), '--list'], capture_output=True, text=True, timeout=timeout)
                except subprocess.TimeoutExpired:
                    return 'killed', line, change
                if listed.returncode:
                    return 'killed', line, change
                for case in listed.stdout.split():
                    try:
                        result = subprocess.run([str(program), case], capture_output=True, timeout=timeout)
                    except subprocess.TimeoutExpired:
                        return 'killed', line, change
                    if result.returncode and result.returncode != game_tests.SKIPPED:
                        return 'killed', line, change
        return ('survived' if built else 'invalid'), line, change


def helper_tests(test, source):
    """the tests beside test that include source whole and have no source of their own"""
    found = []
    for other in sorted(test.parent.glob('*.c')):
        if other == test or (ROOT / other.relative_to(ROOT / 'engine/tests/game')).exists():
            continue
        if source in included_sources(other):
            found.append(other)
    return found


# locals' array lengths, which one more doesn't change, and collision_init's fourth argument, which it never reads
LONGER = re.compile(r'^\s*(?:static |const |struct )*\w+ \**\w+(?:\[\w+\])*\[(\d+)\](?:\[\w+\])*;', re.M)
UNREAD = re.compile(r'\bcollision_init\([^;]*?,\s*COLLISION_\w+,\s*(\d+),')


def harmless(text):
    """the offsets of the numbers one more of which changes nothing a test could see"""
    return {match.start(1) for rule in (LONGER, UNREAD) for match in rule.finditer(text)}


def parse_lines(text):
    first, _, last = text.partition('-')
    return int(first), int(last or first)


def help_kill(helpers, source, found, survivors, jobs, archive, hosts, scratch):
    """the (line, change) of the survivors no helper test kills, and how many one does"""
    left = survivors
    for helper in helpers:
        apart = False
        control, _, _ = try_mutant(helper, source, (0, 0, '', 0, 'none'), archive, hosts, scratch, False, 3600)
        if control != 'survived':
            apart = True
            control, _, _ = try_mutant(helper, source, (0, 0, '', 0, 'none'), archive, hosts, scratch, True, 3600)
        if control != 'survived':
            print(f'{helper.relative_to(ROOT).as_posix()}: fails unchanged, no help')
            continue
        with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
            outcomes = list(pool.map(lambda s: try_mutant(helper, source, found[s[2]], archive, hosts, scratch, apart, 120)[0],
                                     left))
        left = [entry for entry, outcome in zip(left, outcomes) if outcome != 'killed']
    return [entry[:2] for entry in left], len(survivors) - len(left)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('tests', nargs='+')
    parser.add_argument('-j', '--jobs', type=int, default=None)
    parser.add_argument('--max', type=int, help='at most this many mutants per source, chosen at random')
    parser.add_argument('--lines', type=parse_lines, help='only mutants on these lines, A-B')
    parser.add_argument('--all', action='store_true', help="every source a test includes, not its own alone")
    parser.add_argument('--seed', type=int, default=1)
    args = parser.parse_args()
    tests = [t for t in game_tests.test_files() if any(want in t.relative_to(ROOT).as_posix() for want in args.tests)]
    if not tests:
        raise SystemExit('no tests')
    archive = game_tests.sdk_archive(False, args.jobs or 8)
    hosts = game_tests.host_objects(False)
    scratch = game_tests.OUT / 'mutants'
    scratch.mkdir(parents=True, exist_ok=True)
    failed = False
    equivalent = equivalent_mutants()
    for test in tests:
        sources = included_sources(test)
        own = ROOT / test.relative_to(ROOT / 'engine/tests/game')
        if own in sources and not args.all:
            sources = [own]
        for source in sources:
            found = mutants(source.read_text(), source.relative_to(game_tests.ROOT).as_posix())
            same = harmless(source.read_text())
            found = [m for m in found if m[0] not in same]
            if args.lines:
                found = [m for m in found if args.lines[0] <= m[3] <= args.lines[1]]
            if args.max and len(found) > args.max:
                found = sorted(random.Random(args.seed).sample(found, args.max))
            # the source as it is, which must pass, or every mutant would count as killed: all the cases in one
            # process where that passes, as it is quicker, else each in its own
            # a mutant runs out of time at five times the control's run, and a minute at least: a test that runs
            # long would otherwise count every mutant as killed under load
            apart = False
            began = time.monotonic()
            control, _, _ = try_mutant(test, source, (0, 0, '', 0, 'none'), archive, hosts, scratch, timeout=3600)
            if control != 'survived':
                apart = True
                began = time.monotonic()
                control, _, _ = try_mutant(test, source, (0, 0, '', 0, 'none'), archive, hosts, scratch, True, 3600)
            timeout = max(60, 5 * (time.monotonic() - began))
            if control != 'survived':
                print(f'{test.relative_to(ROOT).as_posix()}: fails with {source.relative_to(ROOT).as_posix()} '
                      'unchanged: no score')
                failed = True
                continue
            counts = {'killed': 0, 'survived': 0, 'invalid': 0, 'equivalent': 0}
            survivors = []
            outcomes = []
            with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
                futures = [pool.submit(try_mutant, test, source, m, archive, hosts, scratch, apart, timeout) for m in found]
                for future in futures:
                    outcome, line, change = future.result()
                    counts[outcome] += 1
                    if outcome == 'survived':
                        survivors.append((line, change, len(outcomes)))
                    outcomes.append(outcome)
            name = source.relative_to(ROOT).as_posix()
            survivors, helped = help_kill(helper_tests(test, source) if source == own else [], source, found,
                                          survivors, args.jobs, archive, hosts, scratch)
            counts['survived'] -= helped
            counts['killed'] += helped
            kept = [(line, change) for line, change in survivors if (name, line, change) not in equivalent]
            counts['equivalent'] = len(survivors) - len(kept)
            counts['survived'] -= counts['equivalent']
            survivors = kept
            for line, change in sorted(survivors):
                print(f'survived  {name}:{line}  {change}')
            scored = counts['killed'] + counts['survived']
            score = 100 * counts['killed'] / scored if scored else 100.0
            print(f'{name}: {counts["killed"]} killed, {counts["survived"]} survived, {counts["invalid"]} '
                  f"don't build, {counts['equivalent']} equivalent: {score:.1f}%")
            failed |= bool(survivors)
    shutil.rmtree(scratch, ignore_errors=True)
    return 0


if __name__ == '__main__':
    sys.exit(main())
