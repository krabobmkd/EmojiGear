/* testemojinames <index file> [word or emoji ...]
 * Without words, reads them from stdin, one per line. */
#include <stdio.h>
#include <string.h>
#include "emojinames.h"

/* Text that does not start with a latin letter is taken as an emoji */
static int isEmoji(const char *s)
{
    return ((const unsigned char *)s)[0] >= 0xE0;
}

static void query(const EmojiNames *en, const char *s)
{
    EmojiNameMatch m[8];
    int            i, n;

    if (isEmoji(s)) {
        const char *name = EmojiNames_GetName(en, s);
        printf("%s = %s\n", s, name ? name : "(unknown)");
        return;
    }
    n = EmojiNames_Search(en, s, (int)strlen(s), m, 8);
    printf("%s:", s);
    for (i = 0; i < n; i++)
        printf(" %s #%u/%u", m[i].utf8, m[i].number, m[i].score);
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
