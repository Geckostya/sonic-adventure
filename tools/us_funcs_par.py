"""us_funcs.py table, run as several processes at once.

    python3 tools/us_funcs_par.py [-j N] IMAGE [SOURCE...]

Splits the sources into N shards (default 4) of about equal code size, runs
`us_funcs.py table IMAGE SHARD...` for each in its own scratch folder
(US_OUT/US_SCRATCH/US_TABLE under US_OUT, default build/us/par/wK), and
merges their tables into US_TABLE (default build/us/funcs.tsv) in the same
row order and with the same summary line as one process would write. With
SOURCEs it keeps the other sources' rows of the existing US_TABLE, as
us_funcs.py table does.

The environment (US_SHC, US_EXTRA, US_FLAGS...) goes to every worker
unchanged, but for US_OUT, US_SCRATCH and US_TABLE, which each worker gets
its own of. Two runs at once need different US_OUT.
"""

import os
from pathlib import Path
import subprocess
import sys
import threading
import time

sys.path.insert(0, str(Path(__file__).parent))
import us_match as um  # noqa: E402
from config import Config  # noqa: E402
from us_funcs import overlapping  # noqa: E402


def sources_of(image, only):
    """The sources us_funcs.py table would measure, in its order, each with
    its code size in the reference."""
    config = Config(image)
    cmds = um.load_commands(image)
    found = um.code_sources(config)
    return [(s, sum(e - b for b, e in found[s])) for s in found
            if s in cmds and (not only or s in only)]


def shards(sources, n):
    """Largest first into the lightest shard; each shard keeps table order."""
    order = {s: k for k, (s, _) in enumerate(sources)}
    bins = [[0, []] for _ in range(n)]
    for s, w in sorted(sources, key=lambda t: -t[1]):
        b = min(bins, key=lambda b: b[0])
        b[0] += w
        b[1].append(s)
    return [sorted(b[1], key=order.get) for b in bins if b[1]]


def main(argv):
    jobs = 4
    if argv[:1] == ['-j']:
        jobs, argv = int(argv[1]), argv[2:]
    elif argv and argv[0].startswith('-j'):
        jobs, argv = int(argv[0][2:]), argv[1:]
    if not argv:
        raise SystemExit(__doc__)
    image, only = argv[0], set(argv[1:])
    sources = sources_of(image, only)
    base = Path(os.environ.get('US_OUT', 'build/us/par'))
    final = Path(os.environ.get('US_TABLE', 'build/us/funcs.tsv'))
    parts = shards(sources, max(1, jobs))
    started = time.time()
    procs, tables, lock = [], [], threading.Lock()

    def pump(p):
        for line in p.stdout:
            # the summary line of a shard means nothing alone
            if not line.startswith('matched '):
                with lock:
                    sys.stdout.write(line)
                    sys.stdout.flush()

    threads = []
    for k, part in enumerate(parts):
        out = base / f'w{k}'
        out.mkdir(parents=True, exist_ok=True)
        table = out / 'funcs.tsv'
        if table.exists():
            table.unlink()
        tables.append(table)
        env = dict(os.environ, US_OUT=str(out), US_SCRATCH=str(out), US_TABLE=str(table),
                   PYTHONUNBUFFERED='1')
        p = subprocess.Popen([sys.executable, str(Path(__file__).with_name('us_funcs.py')),
                              'table', image, *part],
                             env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        procs.append(p)
        t = threading.Thread(target=pump, args=(p,))
        t.start()
        threads.append(t)
    for t in threads:
        t.join()
    failed = [k for k, p in enumerate(procs) if p.wait() != 0]
    if failed:
        raise SystemExit(f'shard(s) {failed} failed; {final} left as it was')

    # Rows by source, each source's rows in its shard's order, then the
    # sources in table order, then the kept rows: the list one process sorts
    by_source = {}
    for table in tables:
        if table.exists():
            for line in open(table):
                line = line.rstrip('\n')
                if line:
                    by_source.setdefault(line.split('\t')[0], []).append(line)
    lines = []
    for s, _ in sources:
        lines += by_source.pop(s, [])
    for s, ls in by_source.items():  # none expected
        lines += ls
    if final.exists() and only:
        keep = {}
        for line in open(final):
            t = line.rstrip('\n').split('\t')
            if t[0] not in only:
                keep.setdefault(t[0], []).append(line.rstrip('\n'))
        for ls in keep.values():
            lines += ls
    lines.sort(key=lambda l: int(l.split('\t')[2], 16))
    final.parent.mkdir(parents=True, exist_ok=True)
    final.write_text('\n'.join(lines) + '\n')
    # a function whose US copy ran over another source's start is measured
    # again with the US ends capped, which needs the whole table: one
    # process, the rest of the table kept
    _, again = overlapping(lines)
    if again:
        out = base / 'w0'
        env = dict(os.environ, US_OUT=str(out), US_SCRATCH=str(out), US_TABLE=str(final),
                   PYTHONUNBUFFERED='1')
        subprocess.run([sys.executable, str(Path(__file__).with_name('us_funcs.py')),
                        'table', image, *sorted(again)], env=env, check=True)
        print(f'({len(parts)} processes, {time.time() - started:.0f} s)', file=sys.stderr)
        return
    done = sum(int(l.split('\t')[3]) for l in lines if l.split('\t')[6].startswith('MATCH'))
    total = sum(int(l.split('\t')[3]) for l in lines)
    print(f'matched {done} of {total} bytes ({100 * done / max(1, total):.1f}%), '
          f'{sum(l.split(chr(9))[6].startswith("MATCH") for l in lines)} of {len(lines)} functions')
    print(f'({len(parts)} processes, {time.time() - started:.0f} s)', file=sys.stderr)


if __name__ == '__main__':
    main(sys.argv[1:])
