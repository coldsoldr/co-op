#!/usr/bin/env python3
"""prism's plugin.json controls against what prism.cc reads: word 5 sync (blue click, off / on), word 6 pattern
(fn + green, ramp / arch / zigzag / random, wrapping), word 7 damp (fn + white, continuous, fine, default 0.3), latch
bit 0 freeze (orange click); the four turn defaults (the approved design's 0.6 / 0.7 / 0.55 / 0.45).

    python3 check_controls.py ../../../plugins/prism/plugin.json

Stdlib only, Python 3.8.
"""
import json
import sys

WANT = {
    'sync': dict(action='click', encoder='blue', word=5, kind='steps', steps=['off', 'on'], default=0),
    'pattern': dict(action='fn_turn', encoder='green', word=6, kind='steps', steps=['ramp', 'arch', 'zigzag', 'random'],
                    default=0, wrap=True),
    'damp': dict(action='fn_turn', encoder='white', word=7, kind='continuous', default=9830, fine=True),
    'freeze': dict(action='click', encoder='orange', kind='latch', bit=0),
}
DEFAULTS = [round(v * 32767) for v in (0.6, 0.7, 0.55, 0.45)]


def main():
    meta = json.load(open(sys.argv[1]))
    got = {c['id']: c for c in meta['controls']}
    bad = []
    if set(got) != set(WANT):
        bad.append('controls %r' % sorted(got))
    for cid, want in WANT.items():
        for k, v in want.items():
            if got.get(cid, {}).get(k) != v:
                bad.append('%s.%s = %r, want %r' % (cid, k, got.get(cid, {}).get(k), v))
    if len(meta['defaults']) != 4 or any(abs(a - b) > 1 for a, b in zip(meta['defaults'], DEFAULTS)):
        bad.append('defaults %r, want %r' % (meta['defaults'], DEFAULTS))
    if not 0 < meta['scratch'] <= 180224:
        bad.append('scratch %r' % meta['scratch'])
    if bad:
        sys.exit('prism: plugin.json controls: ' + '; '.join(bad))
    print('prism: plugin.json controls are what prism.cc reads (sync w5, pattern w6, damp w7, freeze bit 0; defaults %r)'
          % meta['defaults'])


if __name__ == '__main__':
    main()
