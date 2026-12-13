/* testemojinames <index file> [word or emoji ...]
 * Without words, reads them from stdin, one per line. */
#include <stdio.h>
#include <string.h>
#include "emojinames.h"

static void putUtf8(unsigned long c)
{
    if (c < 0x80) putchar((int)c);
    else if (c < 0x800) { putchar(0xC0 | (c >> 6)); putchar(0x80 | (c & 63)); }
    else {
        if (c < 0x10000) putchar(0xE0 | (c >> 12));
        else { putchar(0xF0 | (c >> 18)); putchar(0x80 | ((c >> 12) & 63)); }
        putchar(0x80 | ((c >> 6) & 63)); putchar(0x80 | (c & 63));
    }
}

/* First codepoint if it is 3 or 4 bytes long, else 0 */
static unsigned long bigCodepoint(const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    if (p[0] >= 0xF0 && p[1] && p[2] && p[3])
        return ((p[0] & 7UL) << 18) | ((p[1] & 63UL) << 12) | ((p[2] & 63UL) << 6) | (p[3] & 63UL);
    if (p[0] >= 0xE0 && p[1] && p[2])
        return ((p[0] & 15UL) << 12) | ((p[1] & 63UL) << 6) | (p[2] & 63UL);
    return 0;
}

static void query(const EmojiNames *en, const char *s)
{
    EmojiNameMatch m[8];
    unsigned long  cp = bigCodepoint(s);
    int            i, n;

    if (cp) {
        const char *name = EmojiNames_GetName(en, cp);
        printf("%s = %s\n", s, name ? name : "(unknown)");
        return;
    }
    n = EmojiNames_Search(en, s, (int)strlen(s), m, 8);
    printf("%s:", s);
    for (i = 0; i < n; i++) {
        putchar(' ');
        putUtf8(m[i].codepoint);
        if (m[i].needsFE0F) putUtf8(0xFE0F);
        printf(" U+%lX/%u", m[i].codepoint, m[i].score);
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    EmojiNames *en;
    char        line[256];
    int         i;

    if (argc < 2) { printf("usage: %s <index> [word or emoji ...]\n", argv[0]); return 10; }
    en = EmojiNames_Load(argv[1]);
    if (!en) { printf("can't load %s\n", argv[1]); return 10; }
    for (i = 2; i < argc; i++) query(en, argv[i]);
    if (argc == 2)
        while (fgets(line, sizeof(line), stdin)) {
            line[strcspn(line, "\r\n")] = 0;
            query(en, line);
        }
    EmojiNames_Free(en);
    return 0;
}
