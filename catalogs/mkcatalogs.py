#!/usr/bin/env python3
"""Checks the translations of EmojiGear and writes the .catalog files.

    catalogs/mkcatalogs.py          check everything, write EmojiGear.cd and
                                    <language>/EmojiGear.catalog
    catalogs/mkcatalogs.py --new german
                                    write german/EmojiGear.ct, to translate

The messages come from EmojiGear/eglocale.h (keys, numbers) and eglocale.c
(English texts): EmojiGear.cd is generated, don't edit it.

The .cd and .ct files have the FlexCat syntax, but are in UTF-8. Don't compile
them with FlexCat: here each text is converted to what the program needs, the
8-bit charset of the language, or UTF-8 for the messages marked [UTF8].
"""
import codecs
import os
import re
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'EmojiGear')
NAME = 'EmojiGear'

# drawer here: (language name of locale.library, Python charset, code set of
# the catalog: 0 = default, else IANA number). The names, charsets and code sets
# are those of the AmigaOS 3.2 languages.
LANGUAGES = {
    'danish':     ('dansk',      'iso-8859-1', 0),
    'dutch':      ('nederlands', 'iso-8859-1', 0),
    'french':     ('français',   'iso-8859-1', 0),
    'german':     ('deutsch',    'iso-8859-1', 0),
    'greek':      ('greek',      'iso-8859-7', 10),
    'italian':    ('italiano',   'iso-8859-1', 0),
    'norwegian':  ('norsk',      'iso-8859-1', 0),
    'polish':     ('polski',     'iso-8859-2', 5),
    'portuguese': ('português',  'iso-8859-1', 0),
    'russian':    ('russian',    'amiga-1251', 2104),
    'spanish':    ('español',    'iso-8859-1', 0),
    'swedish':    ('svenska',    'iso-8859-1', 0),
    'turkish':    ('türkçe',     'iso-8859-9', 12),
}

# Most characters a text can have: size of the buffers of the program, and
# columns of the "About keymap" page
LIMITS = {
    'MSG_WINDOW_SUBTITLE': 56,
    'MSG_GOTOL_PROMPT': 68,
    'MSG_GOTOL_OK': 30, 'MSG_GOTOL_CANCEL': 30,
    'MSG_TAB_NEW_FILE': 40, 'MSG_ABOUT_TITLE': 47, 'MSG_KEYMAP_TITLE': 47,
    'MSG_STATUS_POSITION': 60,
    'MSG_ENC_LATIN1': 44, 'MSG_ENC_LATIN2': 44, 'MSG_ENC_GREEK': 44,
    'MSG_ENC_TURKISH': 44, 'MSG_ENC_AMIGA1251': 44, 'MSG_ENC_WIN1251': 44,
    'MSG_KEYMAP_COL_STEP': 20, 'MSG_KEYMAP_COL_VALUE': 18,
    'MSG_KEYMAP_NOTREAD': 18, 'MSG_KEYMAP_NOTSET': 18,
    'MSG_KEYMAP_NOTFOUND': 18, 'MSG_KEYMAP_NOLOCALE': 18,
    'MSG_KEYMAP_STEP_NAME': 17, 'MSG_KEYMAP_STEP_LOCALE': 17,
    'MSG_KEYMAP_STEP_DEFAULT': 17,
    'MSG_KEYMAP_KEYMAP': 22, 'MSG_KEYMAP_COL_ENCODING': 22,
    'MSG_KEYMAP_DETECTEDBY': 22, 'MSG_KEYMAP_EDITORUSES': 22,
}


def amiga1251(error):
    """Amiga-1251, the Russian of AmigaOS 3.2, is Latin-1 with the Cyrillic
    letters of windows-1251 (same as KeymapCodes/tools/mktables.py)."""
    special = {'\u20ac': b'\xa4', '\u0401': b'\xa8', '\u2116': b'\xaa', '\u0451': b'\xb8'}
    out = b''
    for c in error.object[error.start:error.end]:
        if c in special:
            out += special[c]
        elif '\u0410' <= c <= '\u044f':
            out += c.encode('cp1251')
        else:
            raise error
    return out, error.end


codecs.register_error('amiga1251', amiga1251)


def encode(text, charset):
    if charset != 'amiga-1251':
        return text.encode(charset)
    for c in text:  # Latin-1 characters replaced by something else
        if c in '\xa4\xa8\xaa\xb8' or c >= '\xc0' and c <= '\xff':
            raise UnicodeEncodeError(charset, text, text.index(c), text.index(c) + 1, '')
    return text.encode('iso-8859-1', 'amiga1251')


class Message:
    def __init__(self, key, number, utf8, english):
        self.key, self.number = key, number
        self.utf8, self.english = utf8, english


def read(path):
    with open(path, encoding='utf-8') as f:
        return f.read()


# ---- C sources ----------------------------------------------------------

C_ESCAPES = {'n': 10, 't': 9, '"': 34, '\\': 92, "'": 39}


def c_strings(source):
    """The strings of a C array initializer, adjacent ones joined."""
    token = re.compile(r'\s+|/\*.*?\*/|//[^\n]*|(,)|"((?:[^"\\]|\\.)*)"', re.S)
    result, current, pos = [], None, 0
    while pos < len(source):
        m = token.match(source, pos)
        if not m:
            sys.exit('eglocale.c: not understood: %r' % source[pos:pos + 40])
        pos = m.end()
        if m.group(1):
            result.append(current)
            current = None
        elif m.group(2) is not None:
            out = bytearray()
            for e in re.finditer(r'\\x([0-9a-fA-F]+)|\\(.)|([^\\])', m.group(2), re.S):
                if e.group(1):
                    out.append(int(e.group(1), 16))
                elif e.group(2):
                    out.append(C_ESCAPES[e.group(2)])
                else:
                    out += e.group(3).encode('utf-8')
            current = (current or b'') + bytes(out)
    if current is not None:
        result.append(current)
    return [s.decode('utf-8') for s in result]


def load_messages():
    header = read(os.path.join(SRC, 'eglocale.h'))
    version = int(re.search(r'#define\s+EG_CATALOG_VERSION\s+(\d+)', header).group(1))
    enum = re.search(r'enum\s*\{(.*?)MSG_COUNT', header, re.S).group(1)
    keys = []
    for m in re.finditer(r'/\*(.*?)\*/|\b(MSG_\w+)', enum, re.S):
        if m.group(2):
            keys.append([m.group(2), False])
        elif '[UTF8]' in m.group(1):
            keys[-1][1] = True
    source = read(os.path.join(SRC, 'eglocale.c'))
    table = re.search(r'defaultStrings\[MSG_COUNT\]\s*=\s*\{(.*?)\n\};', source, re.S)
    texts = c_strings(table.group(1))
    if len(keys) != len(texts):
        sys.exit('eglocale.h has %d keys, eglocale.c %d texts' % (len(keys), len(texts)))
    # each text can have its key in a comment: check that it is the right one
    names = re.findall(r'/\*\s*(MSG_\w+?),?\s*\*/\s*\n\s*"', table.group(1))
    order = [k for k, _ in keys]
    last = -1
    for n in names:
        if n in order:
            if order.index(n) <= last:
                sys.exit('eglocale.c: %s is not at its place' % n)
            last = order.index(n)
    return version, [Message(k, i, u, t) for i, ((k, u), t) in enumerate(zip(keys, texts))]


# ---- .cd / .ct files ----------------------------------------------------

def escape(text):
    r"""Text to file lines: \n written as such, and a line of the file for
    each line of the text."""
    text = text.replace('\\', '\\\\').replace('\n', '\\n')
    parts = re.findall(r'.*?(?<!\\)\\n|.+$', text)
    return '\\\n'.join(parts) if len(parts) > 1 else text


def unescape(text):
    return re.sub(r'\\(.)', lambda m: {'n': '\n', '\\': '\\'}[m.group(1)], text)


def write_cd(messages, version):
    with open(os.path.join(HERE, NAME + '.cd'), 'w', encoding='utf-8') as f:
        f.write('; %s.cd - generated by mkcatalogs.py from eglocale.h and eglocale.c.\n'
                '; Do not edit. This file is in UTF-8.\n'
                '#version %d\n#language english\n;\n' % (NAME, version))
        for m in messages:
            if m.utf8:
                f.write('; [UTF8]\n')
            f.write('%s (%d//)\n%s\n;\n' % (m.key, m.number, escape(m.english)))


def write_new_ct(messages, version, drawer):
    path = os.path.join(HERE, drawer, NAME + '.ct')
    if os.path.exists(path):
        sys.exit(path + ' already exists')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        f.write('## version $VER: %s.catalog %d.0 (01.01.2026)\n## language %s\n## codeset %d\n;\n'
                % ((NAME, version) + (LANGUAGES[drawer][0], LANGUAGES[drawer][2])))
        for m in messages:
            f.write('%s\n%s\n;\n' % (m.key, escape(m.english)))
    print('written', path)


def read_ct(path):
    header, texts, errors = {}, {}, []
    lines = iter(enumerate(read(path).split('\n'), 1))
    for n, line in lines:
        if line.startswith('##'):
            word, _, value = line[2:].strip().partition(' ')
            header[word] = value.strip()
        elif not line or line.startswith(';'):
            continue
        else:
            key = line.strip()
            text = next(lines, (n, ''))[1]
            # an odd number of \ at the end: goes on at the next line
            while (len(text) - len(text.rstrip('\\'))) % 2:
                text = text[:-1] + next(lines, (n, ''))[1]
            if not re.fullmatch(r'MSG_\w+', key):
                errors.append('line %d: key expected, not "%s"' % (n, key))
            elif key in texts:
                errors.append('line %d: %s is there twice' % (n, key))
            else:
                try:
                    texts[key] = unescape(text)
                except KeyError:
                    errors.append('line %d: %s: unknown \\ sequence' % (n, key))
    return header, texts, errors


# ---- checks -------------------------------------------------------------

def formats(text):
    return re.findall(r'%[-0-9.]*l?[a-zA-Z%]', text)


def check(message, text, charset):
    """Errors that would crash or give a wrong display."""
    english = message.english
    if formats(text) != formats(english):
        yield 'formats %s instead of %s' % (formats(text), formats(english))
    if message.key.endswith('_GADGETS') and text.count('|') != english.count('|'):
        yield 'not the same number of |'
    if text.endswith('...') != english.endswith('...'):
        yield '"..." at the end differs'
    if text.endswith('\n') != english.endswith('\n'):
        yield '\\n at the end differs'
    if not text:
        yield 'empty text'
    if len(text) > LIMITS.get(message.key, len(text)):
        yield '%d characters, %d at most' % (len(text), LIMITS[message.key])
    try:
        encode(text, 'utf-8' if message.utf8 else charset)
    except UnicodeEncodeError as e:
        yield 'no "%s" in %s' % (text[e.start:e.end], charset)


# ---- .catalog, IFF CTLG -------------------------------------------------

def chunk(name, data):
    return name + struct.pack('>I', len(data)) + data + b'\0' * (len(data) & 1)


def catalog(header, codeset, language, items):
    strings = b''
    for number, data in items:
        strings += struct.pack('>II', number, len(data) + 1) + data + b'\0'
        strings += b'\0' * (-len(strings) % 4)
    body = (b'CTLG'
            + chunk(b'FVER', header['version'].encode('ascii') + b'\0')
            + chunk(b'LANG', language.encode('iso-8859-1') + b'\0')
            + chunk(b'CSET', struct.pack('>I', codeset) + b'\0' * 28)
            + chunk(b'STRS', strings))
    return chunk(b'FORM', body)


def make(drawer, messages, version):
    language, charset, codeset = LANGUAGES[drawer]
    path = os.path.join(HERE, drawer, NAME + '.ct')
    header, texts, errors = read_ct(path)

    m = re.fullmatch(r'\$VER: %s\.catalog (\d+)\.\d+ \(\d+\.\d+\.\d+\)' % NAME,
                     header.get('version', ''))
    if not m or int(m.group(1)) != version:
        errors.append('version must be "$VER: %s.catalog %d.x (d.m.yyyy)"' % (NAME, version))
    if header.get('language') != language:
        errors.append('language must be ' + language)
    if header.get('codeset') != str(codeset):
        errors.append('codeset must be %d' % codeset)

    known = {m.key for m in messages}
    errors += ['%s: unknown key' % k for k in texts if k not in known]
    items, same = [], []
    for m in messages:
        if m.key not in texts:
            errors.append('%s: not translated' % m.key)
            continue
        text = texts[m.key]
        wrong = ['%s: %s' % (m.key, e) for e in check(m, text, charset)]
        errors += wrong
        if text == m.english:
            same.append(m.key)
        if not wrong:
            items.append((m.number, encode(text, 'utf-8' if m.utf8 else charset)))

    print('%s: %d of %d texts' % (drawer, len(items), len(messages)))
    if same:
        print('  same as English, to check: ' + ', '.join(same))
    if errors:
        for e in errors:
            print('  ERROR ' + e)
        return False
    with open(os.path.join(HERE, drawer, NAME + '.catalog'), 'wb') as f:
        f.write(catalog(header, codeset, language, items))
    return True


def main():
    version, messages = load_messages()
    if len(sys.argv) == 3 and sys.argv[1] == '--new':
        if sys.argv[2] not in LANGUAGES:
            sys.exit('first add %s to LANGUAGES, in this script' % sys.argv[2])
        write_new_ct(messages, version, sys.argv[2])
        return
    if len(sys.argv) > 1:
        sys.exit(__doc__)
    write_cd(messages, version)
    results = [make(d, messages, version) for d in sorted(LANGUAGES)
               if os.path.exists(os.path.join(HERE, d, NAME + '.ct'))]
    if not all(results):
        sys.exit(1)


if __name__ == '__main__':
    main()
