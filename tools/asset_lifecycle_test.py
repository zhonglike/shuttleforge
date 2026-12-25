#!/usr/bin/env python3
"""SYNTHETIC TEST FIXTURE lifecycle audit: resource counting, not exit-code only.
Does NOT count as formal asset sample."""
import gc, json, os, sys, tracemalloc, weakref

def rss_kb():
    with open('/proc/self/status') as f:
        for line in f:
            if line.startswith('VmRSS:'):
                return int(line.split()[1])
    return -1

class Asset:
    def __init__(self, name, size):
        self.name = name
        self.buf = bytearray(size)
        self.released = False
    def release(self):
        self.buf = bytearray()  # idempotent
        self.released = True

def main():
    tracemalloc.start()
    gc.collect()
    base_rss, base_objs = rss_kb(), len(gc.get_objects())
    base_cur, _ = tracemalloc.get_traced_memory()
    refs = []
    for cycle in range(5):
        assets = [Asset(f'a{cycle}-{i}', 200_000) for i in range(10)]
        refs += [weakref.ref(a) for a in assets]
        loaded_rss = rss_kb()
        for a in assets:
            a.release(); a.release()  # idempotent double release
        del assets
        gc.collect()
        print(f'cycle={cycle} loaded_rss_kb={loaded_rss} after_rss_kb={rss_kb()}')
    # failure path: allocate then raise, ensure release in finally
    fail_ref = None
    try:
        a = Asset('fail', 500_000); fail_ref = weakref.ref(a)
        raise ValueError('synthetic_failure')
    except ValueError:
        a.release()
        del a
    gc.collect()
    cur, peak = tracemalloc.get_traced_memory()
    alive = sum(1 for r in refs if r() is not None)
    fail_alive = fail_ref() is not None
    print(f'base_rss_kb={base_rss} final_rss_kb={rss_kb()} rss_delta_kb={rss_kb()-base_rss}')
    print(f'base_objs={base_objs} final_objs={len(gc.get_objects())}')
    print(f'tracemalloc_base={base_cur} current={cur} peak={peak}')
    print(f'weakref_alive={alive}/50 fail_alive={fail_alive}')
    ok = alive == 0 and not fail_alive
    print('LIFECYCLE', 'PASS' if ok else 'FAIL', '(synthetic only, not formal asset)')
    return 0 if ok else 1

if __name__ == '__main__':
    sys.exit(main())
