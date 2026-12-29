#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "emojinames.h"
#include "emojinames_fold.h"

#define HEADER_SIZE    48
#define ENTRY_SIZE     8
#define MAX_WORD       31
#define SCORE_SHIFT    11
#define EMOJI_MASK     0x07FF
#define FILE_VERSION   2
#define ALPHABET_POS   47   /* of the byte in the header */
/* Added when the typed letters are a complete word, not just its start */
#define EXACT_BONUS    16

typedef unsigned char u8;

struct EmojiNames {
    u8           *data;
    const u8     *root;
    const u8     *emojis;
    unsigned int  emojiCount;
    int           alphabet;     /* of its words: ALPHABET_xxx */
};

/* values in the file */
enum { ALPHABET_LATIN = 0, ALPHABET_GREEK, ALPHABET_CYRILLIC };

typedef struct {
    unsigned long offset;
    unsigned int  count;
    unsigned int  subLetters;
} Entry;

/* The file is big-endian and everything in it is at least even aligned, so
 * a 68k reads it directly. */
#if defined(__mc68000__) || defined(__m68k__)
#define RD16(p) (*(const unsigned short *)(p))
#define RD32(p) (*(const unsigned long *)(p))
#else
#define RD16(p) ((unsigned int)(((p)[0] << 8) | (p)[1]))
#define RD32(p) (((unsigned long)(p)[0] << 24) | ((unsigned long)(p)[1] << 16) | \
                 ((unsigned long)(p)[2] << 8) | (unsigned long)(p)[3])
#endif

static int isValid(const u8 *d, unsigned long size)
{
    unsigned long sum = 0, stored, i;

    if (size < HEADER_SIZE || (size & 1) || memcmp(d, "EMNX", 4) != 0 ||
        RD16(d + 4) != FILE_VERSION || RD32(d + 8) != size)
        return 0;
    for (i = 0; i < size; i += 2) sum += RD16(d + i);
    stored = RD32(d + 12);
    sum -= (stored >> 16) + (stored & 0xFFFF);
    return (sum & 0xFFFFFFFFUL) == stored;
}

EmojiNames *EmojiNames_Load(const char *fileName)
{
    EmojiNames *en = NULL;
    u8         *data = NULL;
    long        size;
    FILE       *f = fopen(fileName, "rb");

    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) == 0 && (size = ftell(f)) >= HEADER_SIZE &&
        fseek(f, 0, SEEK_SET) == 0 && (data = malloc(size)) != NULL &&
        fread(data, 1, size, f) == (size_t)size &&
        isValid(data, size) && (en = malloc(sizeof(*en))) != NULL)
    {
        en->data       = data;
        en->root       = data + RD32(data + 16);
        en->emojiCount = RD16(data + 28);
        en->emojis     = data + RD32(data + 32);
        en->alphabet   = data[ALPHABET_POS];
    }
    fclose(f);
    if (!en) free(data);
    return en;
}

void EmojiNames_Free(EmojiNames *en)
{
    if (!en) return;
    free(en->data);
    free(en);
}

/* The one or two a-z letters of a character, NULL if it isn't a letter */
static const char *foldLetter(unsigned int c, int *alphabet)
{
    const char *f;

    if (c >= 0xC0 && c < 0x180) {
        *alphabet = ALPHABET_LATIN;
        f = foldLatin[c - 0xC0];
    } else if (c >= 0x380 && c < 0x3D0) {
        *alphabet = ALPHABET_GREEK;
        f = foldGreek[c - 0x380];
    } else if (c >= 0x400 && c < 0x460) {
        *alphabet = ALPHABET_CYRILLIC;
        f = foldCyrillic[c - 0x400];
    } else {
        return NULL;
    }
    return f[0] ? f : NULL;
}

/* UTF-8 to a-z letters, as the words are in the index. Returns the length, 0
 * if this can't be a word of that alphabet. */
static int foldWord(const char *utf8, int nbBytes, char *out, int alphabet)
{
    const u8 *p = (const u8 *)utf8, *end = p + nbBytes;
    int       n = 0;

    while (p < end) {
        unsigned int c = *p++;
        char         a, b = 0;
        int          from = ALPHABET_LATIN;

        if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (c >= 'a' && c <= 'z') {
            a = (char)c;
        } else if (((c >= 0xC3 && c <= 0xC5) || (c >= 0xCE && c <= 0xD1)) &&
                   p < end && (*p & 0xC0) == 0x80) {
            const char *f = foldLetter(((c & 0x1F) << 6) | (*p++ & 0x3F), &from);
            if (!f) return 0;
            a = f[0];
            b = f[1];
        } else if ((c == 0xCC || c == 0xCD) && p < end &&
                   (*p & 0xC0) == 0x80 && n > 0 &&
                   (c == 0xCC || *p < 0xB0)) {
            p++;                          /* combining accent U+0300..U+036F */
            continue;
        } else {
            return 0;
        }
        if (from != alphabet || n + (b != 0) >= MAX_WORD) return 0;
        out[n++] = a;
        if (b) out[n++] = b;
    }
    return n;
}

static void readEntry(const u8 *p, Entry *e)
{
    e->offset     = RD32(p);
    e->count      = RD16(p + 4);
    e->subLetters = RD16(p + 6);
}

static const u8 *nextWord(const u8 *rec)
{
    unsigned int len = rec[0];
    return rec + 2 + ((len + 1) & ~1U) + 2U * rec[1];
}

/* Finds the run of word records starting with w. Returns its first record
 * and sets *count, which is 0 if there is none. */
static const u8 *findWords(const EmojiNames *en, const char *w, int len,
                           unsigned int *count)
{
    const u8    *table = en->root, *rec;
    unsigned int letters = 2, n, i;
    int          pos = 0, isRoot = 1;
    Entry        e;

    for (;;) {
        unsigned int slot = (unsigned int)(w[pos] - 'a') + (isRoot ? 0 : 1);

        if (letters == 2) {
            slot *= 27;
            if (pos + 1 < len) {
                slot += (unsigned int)(w[pos + 1] - 'a') + 1;
            } else {
                /* Only one letter typed for this pair: take all 27 slots.
                 * The first one is never a sub-table. */
                readEntry(table + slot * ENTRY_SIZE, &e);
                for (i = 1; i < 27; i++)
                    e.count += RD16(table + (slot + i) * ENTRY_SIZE + 4);
                *count = e.count;
                return en->data + e.offset;
            }
        }
        readEntry(table + slot * ENTRY_SIZE, &e);
        pos += (int)letters;
        if (e.subLetters == 0) break;
        table = en->data + e.offset;
        if (pos >= len) {
            *count = e.count;
            return en->data + RD32(table);      /* slot 0: first word */
        }
        letters = e.subLetters;
        isRoot = 0;
    }

    rec = en->data + e.offset;
    *count = e.count;
    if (pos >= len) return rec;

    /* At most 64 sorted words: skip to the first match, count the matches */
    for (i = 0; i < e.count; i++, rec = nextWord(rec)) {
        if (rec[0] >= len && memcmp(rec + 2 + pos, w + pos, len - pos) == 0) {
            const u8 *first = rec;
            for (n = 0; i < e.count; i++, n++, rec = nextWord(rec))
                if (rec[0] < len || memcmp(rec + 2 + pos, w + pos, len - pos) != 0)
                    break;
            *count = n;
            return first;
        }
    }
    *count = 0;
    return rec;
}

int EmojiNames_Search(const EmojiNames *en, const char *utf8, int nbBytes,
                      EmojiNameMatch *matches, int maxMatches)
{
    char         w[MAX_WORD + 1];
    const u8    *rec;
    unsigned int count;
    int          len, found = 0, i;

    if (!en || !utf8 || maxMatches <= 0) return 0;
    len = foldWord(utf8, nbBytes, w, en->alphabet);
    if (len == 0) return 0;

    for (rec = findWords(en, w, len, &count); count > 0;
         count--, rec = nextWord(rec))
    {
        const u8    *p = rec + 2 + ((rec[0] + 1) & ~1);
        unsigned int n = rec[1], bonus = (rec[0] == len) ? EXACT_BONUS : 0;

        for (; n > 0; n--, p += 2) {
            unsigned int v = RD16(p);
            unsigned int score = (v >> SCORE_SHIFT) + bonus;
            unsigned int id = v & EMOJI_MASK;

            /* Sorted by score: the rest of this word can't enter either */
            if (found == maxMatches && score <= matches[found - 1].score) break;

            for (i = 0; i < found && matches[i].number != id; i++) ;
            if (i < found) {
                if (score <= matches[i].score) continue;
            } else if (found < maxMatches) {
                found++;
            } else {
                i--;
            }
            /* Slot i is free: move it up to its place */
            for (; i > 0 && matches[i - 1].score < score; i--)
                matches[i] = matches[i - 1];
            matches[i].number = (unsigned short)id;
            matches[i].score = (unsigned short)score;
        }
    }

    for (i = 0; i < found; i++)
        matches[i].utf8 = (const char *)en->data +
                          RD32(en->emojis + matches[i].number * (unsigned long)ENTRY_SIZE);
    return found;
}

/* Next byte of a UTF-8 string, U+FE0F (EF B8 8F) skipped */
static unsigned int nextByte(const u8 **p)
{
    while ((*p)[0] == 0xEF && (*p)[1] == 0xB8 && (*p)[2] == 0x8F) *p += 3;
    return *(*p)++;
}

/* strcmp() of two emojis without their U+FE0F: the order of the table */
static int compareEmojis(const u8 *a, const u8 *b)
{
    for (;;) {
        unsigned int ca = nextByte(&a), cb = nextByte(&b);
        if (ca != cb) return (int)ca - (int)cb;
        if (!ca) return 0;
    }
}

const char *EmojiNames_GetName(const EmojiNames *en, const char *utf8)
{
    unsigned int lo = 0, hi;

    if (!en || !utf8) return NULL;
    hi = en->emojiCount;
    while (lo < hi) {
        unsigned int  mid = (lo + hi) >> 1;
        const u8     *e = en->emojis + mid * (unsigned long)ENTRY_SIZE;
        int           c = compareEmojis((const u8 *)utf8, en->data + RD32(e));

        if (c == 0) return (const char *)en->data + RD32(e + 4);
        if (c > 0) lo = mid + 1; else hi = mid;
    }
    return NULL;
}
