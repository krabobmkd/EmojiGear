#!/usr/bin/env python3
"""Compare testemojinames with a brute-force search for every prefix of every
word, plus near misses.  usage: check_index.py <testemojinames> <index> ..."""
import bisect, os, re, struct, subprocess, sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '../tools'))
from mkemojinames import CYRILLIC, GREEK

LETTERS = {n: {code: c for c, code in codes.items() if c != 'ς'}
           for n, codes in (GREEK, CYRILLIC)}


def typed(w, alphabet):
    """The word of the index as the user types it, None if it can't be typed"""
    if alphabet == 0:
        return w
    codes = re.findall('z.?|.', w)
    if any(c not in LETTERS[alphabet] for c in codes):
        return None
    return ''.join(LETTERS[alphabet][c] for c in codes)

BONUS = 16
exe = sys.argv[1]
for path in sys.argv[2:]:
    d = open(path, 'rb').read()
    woff, wend, n, nw, eoff = struct.unpack('>IIHHI', d[20:36])
    emo = [struct.unpack('>II', d[eoff + 8*i:eoff + 8*i + 8]) for i in range(n)]
    words, p = [], woff
    while p < wend:
        l, c = d[p], d[p + 1]
        q = p + 2 + (l + 1 & ~1)
        words.append((d[p + 2:p + 2 + l].decode(), struct.unpack('>%dH' % c, d[q:q + 2*c])))
        p = q + 2*c
    assert p == wend and len(words) == nw and words == sorted(words)
    qs = {w[:i] for w, _ in words for i in range(1, len(w) + 1)}
    qs |= {a + b for a in map(chr, range(97, 123)) for b in map(chr, range(97, 123))}
    qs |= {q + x for q in list(qs) for x in 'aqz'}
    qs = sorted(q for q in qs if len(q) < 31 and typed(q, d[47]))
    def string(o):
        return d[o:d.index(b'\0', o)].decode()
    # the reverse index must be sorted as the C side searches it
    keys = [string(e).replace('\ufe0f', '').encode() for e, _ in emo]
    assert keys == sorted(keys) and len(set(keys)) == len(keys)
    names = [(string(e), string(o)) for e, o in emo if ord(string(e)[0]) >= 0x800]
    inp = '\n'.join([typed(q, d[47]) for q in qs] + [c for c, _ in names]) + '\n'
    out = subprocess.run([exe, path], input=inp, capture_output=True, encoding='utf8')
    assert out.returncode == 0, out.stderr
    lines = out.stdout.splitlines()
    assert len(lines) == len(qs) + len(names)
    for q, line in zip(qs, lines):
        best = {}
        a = bisect.bisect_left(words, (q,))
        for w, em in words[a:bisect.bisect_left(words, (q + '~',))]:
            if w.startswith(q):
                for v in em:
                    cp = v & 2047
                    best[cp] = max(best.get(cp, 0), (v >> 11) + (BONUS if w == q else 0))
        got = [(int(a), int(b)) for a, b in re.findall(r'#(\d+)/(\d+)', line)]
        want = sorted(best.values(), reverse=True)[:8]
        # equal scores may come in any order
        assert [s for _, s in got] == want, (q, got, want)
        assert len({c for c, _ in got}) == len(got) and all(best[c] == s for c, s in got), q
    for (c, name), line in zip(names, lines[len(qs):]):
        assert line == '%s = %s' % (c, name), line
    print('%s: %d prefixes, %d names OK' % (path, len(qs), len(names)))
