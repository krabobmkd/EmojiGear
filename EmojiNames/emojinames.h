#ifndef EMOJINAMES_H
#define EMOJINAMES_H
/*
 * emojinames: find emojis from the first letters of a word, and find the
 * name of an emoji. One index file per language, made by
 * tools/mkemojinames.py, which also documents the file format.
 *
 * Plain C, no Amiga dependency. After loading, the index is read-only and
 * nothing is allocated, so several tasks can search it at the same time.
 */

/* Suggested number of typed letters before searching. Shorter prefixes work
 * too, they only match more words. */
#define EMOJINAMES_MIN_LETTERS 3

typedef struct EmojiNames EmojiNames;

typedef struct EmojiNameMatch {
    unsigned long codepoint;
    /* Non-zero if U+FE0F should be written after codepoint in the text, so
     * that other systems show it in color. utf8rastport ignores U+FE0F. */
    unsigned short needsFE0F;
    unsigned short score;
} EmojiNameMatch;

/* Load a whole index file in memory. NULL if missing, damaged or no memory. */
EmojiNames *EmojiNames_Load(const char *fileName);
void EmojiNames_Free(EmojiNames *en);      /* NULL is allowed */

/* Fill matches[] with the best emojis for the typed UTF-8 letters, best
 * first. Case and accents are ignored. Returns how many were written: 0 if
 * nothing matches or if the text has anything else than latin letters. */
int EmojiNames_Search(const EmojiNames *en, const char *utf8, int nbBytes,
                      EmojiNameMatch *matches, int maxMatches);

/* Zero-terminated UTF-8 name, valid until EmojiNames_Free(). NULL if the
 * emoji is not in the index. */
const char *EmojiNames_GetName(const EmojiNames *en, unsigned long codepoint);

#endif
