import os, random, sys, tempfile, threading, time, shutil
sys.path.insert(0, '/home/user/OpenXTalk-Beyond/tools/ci')
import fuzz_import as fz
REPO = '/home/user/OpenXTalk-Beyond'
SEEDS = ['revzip/revziptest.rev', 'revxml/revxmltest.rev', 'engine/library_test.livecode', 'engine/widget_test.livecode',
         'ide/Plugins/Quick Dictionary.livecode', 'ide/Documentation/rev/Color Names Reference.rev', 'lcidlc/test_harness.rev']
seeds = [(s, open(os.path.join(REPO, s), 'rb').read()) for s in SEEDS]
engine = sys.argv[1] + '/standalone-community'
minutes = float(sys.argv[2]); jobs = int(sys.argv[3]); out = sys.argv[4]
os.makedirs(out, exist_ok=True)
deadline = time.time() + minutes * 60
lock = threading.Lock(); counts = {'cases': 0, 'crash': 0, 'hang': 0, 'exit': 0}; found = []
def work(i):
    rng = random.Random('stack:%d' % i)
    folder = tempfile.mkdtemp(prefix='sfz-'); home = os.path.join(folder, 'home'); os.makedirs(home)
    env = dict(os.environ, HOME=home); n = 0
    while time.time() < deadline:
        n += 1
        name, data = rng.choice(seeds)
        d = fz.mutate(rng, data)
        case = os.path.join(folder, 'case'); shutil.rmtree(case, ignore_errors=True); os.makedirs(case)
        path = os.path.join(case, 'case' + os.path.splitext(name)[1])
        open(path, 'wb').write(d)
        r, st, o = fz.run_case(engine, '/tmp/stackfuzz/loader.livecodescript', 'stack', path, 15, env, folder, 2)
        with lock:
            counts['cases'] += 1
            if r != 'ok':
                counts[r] += 1
                if len(found) < 30:
                    fn = os.path.join(out, '%s-w%d-%d%s' % (r, i, n, os.path.splitext(name)[1]))
                    open(fn, 'wb').write(d)
                    open(fn + '.txt', 'w').write('%s %s %s\n%s' % (name, r, st, o[-2000:]))
                found.append((r, name, st))
ts = [threading.Thread(target=work, args=(i,)) for i in range(jobs)]
[t.start() for t in ts]; [t.join() for t in ts]
print(counts)
from collections import Counter
print(Counter((r, n) for r, n, s in found).most_common(20))
