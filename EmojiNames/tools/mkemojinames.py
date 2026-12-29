#!/usr/bin/env python3
r"""Build <lang>.emojidx files from Unicode CLDR annotations.

usage: mkemojinames.py --cldr data/cldr --font ../Fonts/NotoColorEmoji32.ttf \
                       --out index en fr es de it pl sv da nl no pt el ru tr
       mkemojinames.py --fold-header emojinames_fold.h

Needs python3-fonttools. Kept: the emojis the font draws as one glyph, one
codepoint or a sequence (ZWJ, flag, keycap: utf8rastport.library V7 draws them
through the font's GSUB ligatures). Not kept: skin tone variants, EmojiGear
offers the tones of an emoji itself. Names come from CLDR annotations, and
annotationsDerived for sequences (ann_derived_<lang>.json). If a language lacks
the flags, territories_<lang>.json gives the names of the countries.

Greek and Russian words are stored with a-z letters too: see ALPHABETS. This
code never leaves the index, it only makes all the languages work the same.

File format, version 2. All big-endian, all offsets from start of file:

  header (48 bytes)
     0 'EMNX'     4 u16 version      6 u16 header size
     8 u32 file size                12 u32 checksum (see checksum())
    16 u32 root table offset        20 u32 words offset    24 u32 words end
    28 u16 emoji count              30 u16 word count
    32 u32 emoji table offset       36 u32 names offset    40 char lang[7]
    47 u8 alphabet of the words: 0 latin, 1 greek, 2 cyrillic
  letter tables: arrays of { u32 offset; u16 wordCount; u16 subLetters }
     Root has 26*27 entries: first letter * 27 + (0, or second letter + 1).
     Slot 0 of each 27 means "the word stops here".
     subLetters 0: offset is the first word record.
     subLetters 1 or 2: offset is a deeper table of 27 or 27*27 entries,
     built when a list has more than 64 words. Slot 0 of it is always a list.
     Offsets are valid even if wordCount is 0, and words are sorted over the
     whole file, so every prefix is one contiguous run of records.
  word records, even aligned:
     u8 wordLen; u8 emojiCount; char word[]; pad; u16 emoji[]
     emoji = score << 11 | emoji number, best score first.
  emoji table, sorted by the UTF-8 bytes of the emojis without their U+FE0F
  (this is also the reverse index):
     { u32 emoji offset; u32 name offset }
  strings: zero-terminated UTF-8, the emojis as they should be written (with
     U+FE0F where it is needed for the colour form), and their names.
"""
import argparse, json, os, re, struct, unicodedata
from collections import defaultdict

SPLIT = 64
HEADER = 48
VERSION = 2
TONES = range(0x1F3FB, 0x1F400)
SPECIAL = {'œ': 'oe', 'æ': 'ae', 'ß': 'ss', 'ø': 'o', 'ł': 'l', 'đ': 'd',
           'ð': 'd', 'þ': 'th', 'ı': 'i', 'ħ': 'h', 'ŧ': 't', 'ŋ': 'n',
           'ĸ': 'k', 'ŉ': 'n', 'ĳ': 'ij', 'ſ': 's'}
STOP = {
    'en': 'and the of with in on at to for or from',
    'fr': 'et de du des la le les un une avec en au aux sur pour',
    'de': 'und der die das den dem mit von im am auf ein eine fur',
    'es': 'de del la las el los un una y con en al para por sin',
    'it': 'di del della dei delle il lo la le gli un una con in al alla per da e',
    'pl': 'ze na do od dla po we za oraz',
    'sv': 'och med av en ett den det de till for som pa',
    'da': 'og med af en et den det de til for som pa',
    'no': 'og med av en et den det de til for som pa',
    'nl': 'en de het een van met in op aan voor te',
    'pt': 'de do da dos das os as um uma com em no na nos nas para por ao',
    'tr': 've ile bir icin',
    'el': 'και το τα τη την τον του της των οι με σε στο στη στην από για ένα μια',
    'ru': 'на со из от до для по за под или не',
}

# Alphabets other than latin: number in the header, code of each letter. A code
# is one a-y letter, or z and a letter if there are too many letters, for the
# rare ones: no code is the start of another one, so the prefix of a word is
# also the prefix of its code. Letters are without accents: й is и, ё is е.
def alphabet(number, letters, rare=''):
    code = {c: chr(97 + i) for i, c in enumerate(letters)}
    code.update((c, 'z' + chr(97 + i)) for i, c in enumerate(rare))
    assert len(letters) <= (25 if rare else 26)
    return number, code

GREEK = alphabet(1, 'αβγδεζηθικλμνξοπρστυφχψω')
GREEK[1]['ς'] = GREEK[1]['σ']
CYRILLIC = alphabet(2, 'абвгдежзиклмнопрстухчшыья', 'фцщъэю')
ALPHABETS = {'el': GREEK, 'ru': CYRILLIC}

# Files completing the ones of the language, the last one wins
SOURCES = {'pt': ('pt', 'pt-PT')}
# Word of the flag names, for the names made from territories_<lang>.json
FLAG_WORD = {'da': 'flag', 'pt-PT': 'bandeira'}
# Not in CLDR 49
NAMES = {
    'da': {'#\u20e3': 'tast: #', '*\u20e3': 'tast: *', '\U0001f51f': 'tast: 10',
           'gbeng': 'flag: England', 'gbsct': 'flag: Skotland', 'gbwls': 'flag: Wales'},
    'sv': {'#\u20e3': 'tangent: #', '*\u20e3': 'tangent: *', '\U0001f51f': 'tangent: 10'},
}


def strip_accents(s):
    return ''.join(c for c in unicodedata.normalize('NFD', s)
                   if not unicodedata.combining(c))


def fold(s):
    """Lower case, no accents. emojinames.c does the same (generated table)."""
    return strip_accents(''.join(SPECIAL.get(c, c) for c in s.lower()))


def words_in(s, lang, stop=()):
    """The words of a text, as they are in the index"""
    if lang not in ALPHABETS:
        return words_of(s, stop)
    codes = ALPHABETS[lang][1]
    out = []
    for w in re.findall(r'[^\W\d_]+', strip_accents(s.lower())):
        if len(w) >= 2 and all(c in codes for c in w):
            w = ''.join(codes[c] for c in w)
            if len(w) <= 31 and w not in stop:
                out.append(w)
    return out


def words_of(s, stop=()):
    return [w for w in re.findall('[a-z]+', fold(s))
            if 2 <= len(w) <= 31 and w not in stop]


def write_fold_header(path):
    def latin(c):
        f = fold(c)
        return f if re.fullmatch('[a-z]{1,2}', f) else ''

    def coded(codes):
        return lambda c: codes.get(strip_accents(c.lower()), '')

    with open(path, 'w') as o:
        o.write('/* Generated by tools/mkemojinames.py --fold-header */\n'
                '/* Letters to one or two a-z letters, 0 = not a letter */\n')
        for name, first, end, code in (
                ('foldLatin', 0xC0, 0x180, latin),
                ('foldGreek', 0x380, 0x3D0, coded(GREEK[1])),
                ('foldCyrillic', 0x400, 0x460, coded(CYRILLIC[1]))):
            rows = []
            for cp in range(first, end):
                f = code(chr(cp))
                rows.append('{%s,%s}' % tuple("'%s'" % c if c else '0'
                                              for c in (f[0:1], f[1:2])))
            o.write('/* U+%04X..U+%04X */\n'
                    'static const char %s[0x%X - 0x%X][2] = {\n'
                    % (first, end - 1, name, end, first))
            for i in range(0, len(rows), 8):
                o.write('    ' + ', '.join(rows[i:i + 8]) + ',\n')
            o.write('};\n')


def text(key):
    return ''.join(map(chr, key))


def font_glyphs(font):
    """The font's cmap, and the codepoint sequences its GSUB ligatures draw
    as one glyph, as tuples without U+FE0F (utf8rastport skips it)."""
    from fontTools.ttLib import TTFont
    f = TTFont(font)
    cmap = f.getBestCmap()
    rev = {g: c for c, g in cmap.items()}
    seqs = set()
    if 'GSUB' in f:
        for lookup in f['GSUB'].table.LookupList.Lookup:
            for st in lookup.SubTable:
                st = getattr(st, 'ExtSubTable', st)
                for first, ligs in getattr(st, 'ligatures', {}).items():
                    for lig in ligs:
                        g = [first] + list(lig.Component)
                        if all(x in rev for x in g):
                            seqs.add(tuple(rev[x] for x in g))
    return cmap, seqs


def load_emojis(cldr, font):
    """{key: text}: key is the codepoint tuple without U+FE0F, text the
    fully-qualified emoji, as it should be written."""
    cmap, seqs = font_glyphs(font)
    out = {}
    for line in open(os.path.join(cldr, 'emoji-test.txt'), encoding='utf8'):
        m = re.match(r'([0-9A-F ]+?)\s*; fully-qualified', line)
        if m:
            s = [int(x, 16) for x in m[1].split()]
            key = tuple(c for c in s if c != 0xFE0F)
            if any(c in TONES for c in key):
                continue
            if (key in seqs) if len(key) > 1 else (key[0] in cmap):
                out[key] = text(s)
    return out


def emojis_in(s):
    """Split a string of emojis into keys: a codepoint, with what joins it
    (ZWJ and the next one, keycap, skin tone, tags, second flag letter)."""
    out, cur = [], []
    for c in (ord(x) for x in s if not x.isspace()):
        if c == 0xFE0F:
            continue
        if cur and (c in (0x200D, 0x20E3) or c in TONES or
                    0xE0020 <= c <= 0xE007F or cur[-1] == 0x200D or
                    (len(cur) == 1 and 0x1F1E6 <= cur[0] <= 0x1F1FF and
                     0x1F1E6 <= c <= 0x1F1FF)):
            cur.append(c)
        else:
            if cur:
                out.append(tuple(cur))
            cur = [c]
    if cur:
        out.append(tuple(cur))
    return out


def load_names(cldr, lang):
    """{emoji without U+FE0F: annotation} of a language of the index"""
    ann = {}
    for source in SOURCES.get(lang, (lang,)):
        own = load_annotations(cldr, source)
        add_flags(own, cldr, source)
        for k, v in NAMES.get(source, {}).items():
            if len(k) == 5:  # subdivision flag
                k = '\U0001f3f4' + ''.join(chr(0xE0000 + ord(c)) for c in k) + '\U000e007f'
            own.setdefault(k, {'tts': [v]})
        for k, v in own.items():
            ann[k] = dict(ann.get(k, {}), **v)
    return ann


def add_flags(ann, cldr, source):
    path = os.path.join(cldr, 'territories_%s.json' % source)
    if not os.path.exists(path):
        return
    main = json.load(open(path, encoding='utf8'))['main'][source]
    for code, name in main['localeDisplayNames']['territories'].items():
        if re.fullmatch('[A-Z]{2}', code):
            flag = ''.join(chr(0x1F1E6 + ord(c) - 65) for c in code)
            if 'tts' not in ann.get(flag, {}):
                ann[flag] = {'tts': ['%s: %s' % (FLAG_WORD[source], name)]}


def load_annotations(cldr, lang):
    """{emoji without U+FE0F: annotation}, the main file over the derived one"""
    ann = {}
    for name, root in (('ann_derived_%s.json', 'annotationsDerived'),
                       ('ann_%s.json', 'annotations')):
        path = os.path.join(cldr, name % lang)
        if os.path.exists(path):
            for k, v in json.load(open(path, encoding='utf8'))[root]['annotations'].items():
                ann[k.replace('\ufe0f', '')] = v
    return ann


def load_popularity(path):
    pop = {}
    for line in open(path, encoding='utf8'):
        if line.strip() and not line.startswith('#'):
            tier, chars = line.split(None, 1)
            for cp in emojis_in(chars):
                pop[cp] = int(tier)
    return pop


def checksum(b):
    """Sum of big-endian u16, the checksum field itself counting as 0."""
    return sum(struct.unpack('>%dH' % (len(b) // 2), b)) & 0xFFFFFFFF


def build(lang, args, emojis, pop):
    ann = load_names(args.cldr, lang)
    # sorted as their UTF-8 bytes: the C side searches names this way
    cps = sorted(k for k in emojis if 'tts' in ann.get(text(k), {}))
    for k in sorted(set(emojis) - set(cps)):
        print('  %s: no name for %s, skipped' % (lang, ' '.join('U+%X' % c for c in k)))
    num = {cp: i for i, cp in enumerate(cps)}
    assert len(cps) <= 2048

    # score 0..31 = popularity (0..15) + how well the word describes the emoji
    words = defaultdict(dict)
    stop = words_in(STOP.get(lang, ''), lang)

    def add(word, cp, quality):
        score = quality + pop.get(cp, 0)
        words[word][cp] = max(score, words[word].get(cp, 0))

    for cp in cps:
        a = ann[text(cp)]
        name = words_in(a['tts'][0], lang, stop)
        for w in name:
            add(w, cp, 16 if len(name) == 1 else 12)
        for kw in a.get('default', []):
            ws = words_in(kw, lang, stop)
            for w in ws:
                add(w, cp, 6 if len(ws) == 1 else 0)
    extra = os.path.join(args.data, 'extra_%s.txt' % lang)
    if os.path.exists(extra):
        for line in open(extra, encoding='utf8'):
            if ':' in line and not line.startswith('#'):
                ws, chars = line.split(':', 1)
                for w in words_in(ws, lang):
                    for cp in emojis_in(chars):
                        if cp in num:
                            add(w, cp, 6)
                        else:
                            print('  %s: %s not in font, ignored' % (extra, text(cp)))

    # word records
    allwords = sorted(words)
    recs, off = bytearray(), {}
    for w in allwords:
        off[w] = len(recs)
        e = sorted(words[w].items(), key=lambda x: (-x[1], x[0]))[:255]
        recs += struct.pack('BB', len(w), len(e)) + w.encode()
        recs += b'\0' * (len(recs) & 1)
        for cp, score in e:
            recs += struct.pack('>H', score << 11 | num[cp])

    # letter tables, as lists of [relative offset, count, subLetters]
    tables = []

    def make_table(group, start, pos, letters):
        """group: sorted words sharing their first pos letters."""
        t = []
        me = len(tables)
        tables.append(t)
        first = range(26) if pos == 0 else range(27)
        slots = [(a, b) for a in first for b in range(27)] if letters == 2 \
            else [(a, 0) for a in range(27)]
        root = pos == 0
        buckets = defaultdict(list)
        for w in group:
            c = [ord(x) - 96 for x in w[pos:pos + letters]] + [0, 0]
            buckets[(c[0] - 1 if root else c[0], c[1] if letters == 2 else 0)].append(w)
        for s in slots:
            b = buckets.get(s, [])
            stops = (s[1] == 0 if letters == 2 else s[0] == 0)
            if len(b) > SPLIT and not stops:
                sub = make_table(b, start, pos + letters, args.sub_letters)
                t.append([sub, len(b), args.sub_letters])
            else:
                t.append([start, len(b), 0])
            if b:
                last = b[-1]
                i = allwords.index(last) + 1
                start = off[allwords[i]] if i < len(allwords) else len(recs)
        return me

    make_table(allwords, 0, 0, 2)
    tpos, p = [], HEADER
    for t in tables:
        tpos.append(p)
        p += 8 * len(t)
    words_off = p
    tab = b''.join(struct.pack('>IHH', tpos[o] if sub else words_off + o, n, sub)
                   for t in tables for o, n, sub in t)
    words_end = words_off + len(recs)
    emoji_off = words_end + (-words_end & 3)
    names_off = emoji_off + 8 * len(cps)
    etab, names = bytearray(), bytearray()
    for cp in cps:
        emoji = names_off + len(names)
        names += emojis[cp].encode() + b'\0'
        etab += struct.pack('>II', emoji, names_off + len(names))
        names += unicodedata.normalize('NFC', ann[text(cp)]['tts'][0]).encode() + b'\0'
    names += b'\0' * (-(names_off + len(names)) & 3)
    size = names_off + len(names)

    def header(ck):
        return struct.pack('>4sHHIIIIIHHII7sB', b'EMNX', VERSION, HEADER, size, ck,
                           HEADER, words_off, words_end, len(cps), len(allwords),
                           emoji_off, names_off, lang.encode(),
                           ALPHABETS[lang][0] if lang in ALPHABETS else 0)
    body = tab + bytes(recs) + b'\0' * (emoji_off - words_end) + bytes(etab) + bytes(names)
    data = header(checksum(header(0) + body)) + body
    assert len(data) == size
    path = os.path.join(args.out, lang + '.emojidx')
    open(path, 'wb').write(data)
    print('%s: %d bytes, %d emojis, %d words; tables %d (%d deeper), words %d, '
          'reverse index %d' % (path, size, len(cps), len(allwords), len(tab),
                                len(tables) - 1, len(recs), len(etab) + len(names)))


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    ap = argparse.ArgumentParser()
    ap.add_argument('--cldr')
    ap.add_argument('--font')
    ap.add_argument('--out', default='.')
    ap.add_argument('--data', default=os.path.join(here, '..', 'data'))
    ap.add_argument('--sub-letters', type=int, choices=(1, 2), default=1)
    ap.add_argument('--fold-header')
    ap.add_argument('langs', nargs='*')
    args = ap.parse_args()
    if args.fold_header:
        write_fold_header(args.fold_header)
    if args.langs:
        if not args.cldr or not args.font:
            ap.error('--cldr and --font are needed to build an index')
        emojis = load_emojis(args.cldr, args.font)
        pop = load_popularity(os.path.join(args.data, 'popularity.txt'))
        for lang in args.langs:
            build(lang, args, emojis, pop)


if __name__ == '__main__':
    main()
