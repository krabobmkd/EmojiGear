/*
 * testkmccore.c - host test of kmc_core.c + kmc_tables.c (no Amiga needed).
 *
 *   gcc -Wall -fsanitize=address,undefined -I.. testkmccore.c ../kmc_core.c ../kmc_tables.c -o testkmccore
 *   ./testkmccore
 */
#include <stdio.h>
#include <string.h>
#include "kmc_core.h"

static int failures = 0;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* The Latin-2 table used by UniTextEditor before the library (0xA0-0xFF). */
static const ULONG old_latin2[96] = {
    0x00A0, 0x0104, 0x02D8, 0x0141, 0x00A4, 0x013D, 0x015A, 0x00A7,
    0x00A8, 0x0160, 0x015E, 0x0164, 0x0179, 0x00AD, 0x017D, 0x017B,
    0x00B0, 0x0105, 0x02DB, 0x0142, 0x00B4, 0x013E, 0x015B, 0x02C7,
    0x00B8, 0x0161, 0x015F, 0x0165, 0x017A, 0x02DD, 0x017E, 0x017C,
    0x0154, 0x00C1, 0x00C2, 0x0102, 0x00C4, 0x0139, 0x0106, 0x00C7,
    0x010C, 0x00C9, 0x0118, 0x00CB, 0x011A, 0x00CD, 0x00CE, 0x010E,
    0x0110, 0x0143, 0x0147, 0x00D3, 0x00D4, 0x0150, 0x00D6, 0x00D7,
    0x0158, 0x016E, 0x00DA, 0x0170, 0x00DC, 0x00DD, 0x0162, 0x00DF,
    0x0155, 0x00E1, 0x00E2, 0x0103, 0x00E4, 0x013A, 0x0107, 0x00E7,
    0x010D, 0x00E9, 0x0119, 0x00EB, 0x011B, 0x00ED, 0x00EE, 0x010F,
    0x0111, 0x0144, 0x0148, 0x00F3, 0x00F4, 0x0151, 0x00F6, 0x00F7,
    0x0159, 0x016F, 0x00FA, 0x0171, 0x00FC, 0x00FD, 0x0163, 0x02D9
};

int main(void)
{
    const struct KmcCharset *cs;
    ULONG b;

    /* bytes from the OS3.2 probe, RUSWIN keymap */
    CHECK(kmc_code_to_unicode(2104, 0xE9) == 0x0439, "Q -> й");
    CHECK(kmc_code_to_unicode(2104, 0xC9) == 0x0419, "shift Q -> Й");
    CHECK(kmc_code_to_unicode(2104, 0xB8) == 0x0451, "0x3A -> ё");
    CHECK(kmc_code_to_unicode(2104, 0xA8) == 0x0401, "shift 0x3A -> Ё");
    CHECK(kmc_code_to_unicode(2104, 0xB9) == 0x00B9, "alt 1 -> ¹");
    CHECK(kmc_code_to_unicode(2104, 0xA9) == 0x00A9, "©");
    CHECK(kmc_code_to_unicode(2104, 0xAA) == 0x2116, "№");
    CHECK(kmc_code_to_unicode(2104, 0xA4) == 0x20AC, "€");
    CHECK(kmc_code_to_unicode(2104, 'q') == 'q', "ascii");

    /* Latin-1 and fallbacks */
    for (b = 0; b < 256; b++) {
        CHECK(kmc_code_to_unicode(4, b) == b, "latin1 %02X", b);
        CHECK(kmc_code_to_unicode(0, b) == b, "mib 0 = latin1 %02X", b);
        CHECK(kmc_code_to_unicode(9999, b) == b, "unknown = latin1 %02X", b);
    }
    CHECK(kmc_code_to_unicode(4, 0x100) == 0, "code > 0xFF");

    /* same Latin-2 as before */
    for (b = 0xA0; b < 0x100; b++)
        CHECK(kmc_code_to_unicode(5, b) == old_latin2[b - 0xA0], "latin2 %02X", b);

    /* Turkish and Greek letters */
    CHECK(kmc_code_to_unicode(12, 0xDD) == 0x0130, "İ");
    CHECK(kmc_code_to_unicode(12, 0xFD) == 0x0131, "ı");
    CHECK(kmc_code_to_unicode(12, 0xF0) == 0x011F, "ğ");
    CHECK(kmc_code_to_unicode(10, 0xE1) == 0x03B1, "α");
    CHECK(kmc_code_to_unicode(10, 0xAE) == 0, "8859-7 hole");

    /* every defined byte comes back unchanged */
    for (cs = kmc_charsets; cs->mib; cs++) {
        for (b = 0x80; b < 0x100; b++) {
            ULONG u = kmc_code_to_unicode(cs->mib, b);
            if (u) CHECK(kmc_unicode_to_code(cs->mib, u) == b, "%s %02X roundtrip", cs->mimeName, b);
        }
    }
    CHECK(kmc_unicode_to_code(2104, 0x0439) == 0xE9, "й -> E9");
    CHECK(kmc_unicode_to_code(2104, 0x00E9) == 0, "é not in Amiga-1251");
    CHECK(kmc_unicode_to_code(4, 0x0439) == 0, "й not in Latin-1");
    CHECK(kmc_unicode_to_code(4, 'A') == 'A', "ascii");
    CHECK(kmc_unicode_to_code(4, 0x1F600) == 0, "emoji");

    /* names */
    CHECK(kmc_codeset_from_name("ISO-8859-2") == 5, "ISO-8859-2");
    CHECK(kmc_codeset_from_name("iso_8859-2") == 5, "iso_8859-2");
    CHECK(kmc_codeset_from_name("Latin2") == 5, "Latin2");
    CHECK(kmc_codeset_from_name("LATIN2") == 5, "LATIN2");
    CHECK(kmc_codeset_from_name("Amiga-1251") == 2104, "Amiga-1251");
    CHECK(kmc_codeset_from_name("cp1251") == 2251, "cp1251");
    CHECK(kmc_codeset_from_name("KOI8-R") == 2084, "KOI8-R");
    CHECK(kmc_codeset_from_name("2104") == 2104, "2104");
    CHECK(kmc_codeset_from_name("2104\n") == 2104, "2104 newline");
    CHECK(kmc_codeset_from_name("0") == 4, "0");
    CHECK(kmc_codeset_from_name("106") == 0, "UTF-8 not supported");
    CHECK(kmc_codeset_from_name("latin") == 0, "prefix only");
    CHECK(kmc_codeset_from_name("") == 0, "empty");
    CHECK(kmc_codeset_from_name(NULL) == 0, "NULL");
    CHECK(kmc_codeset_from_name("a-very-long-name-that-does-not-fit-the-buffer-at-all") == 0, "long");
    CHECK(strcmp(kmc_codeset_name(2104), "Amiga-1251") == 0, "name 2104");
    CHECK(strcmp(kmc_codeset_name(0), "ISO-8859-1") == 0, "name 0");
    CHECK(kmc_codeset_name(106) == NULL, "name 106");

    /* keymaps */
    {
        static const char *rus[] = { "RUSWIN", "usrus", "rusus", "drus", "gbrus", "rusd",
                                     "rusgb", "rusuae", "uaerus", "winrus" };
        unsigned i;
        for (i = 0; i < sizeof(rus) / sizeof(rus[0]); i++)
            CHECK(kmc_codeset_from_keymap_name(rus[i]) == 2104, "%s", rus[i]);
        CHECK(kmc_codeset_from_keymap_name("usa") == 0, "usa");
        CHECK(kmc_codeset_from_keymap_name("usa1") == 0, "usa1");
        CHECK(kmc_codeset_from_keymap_name("pl") == 0, "pl");
        /* names read from the OS3.2 keymap files (osloc/Keymaps) */
        CHECK(kmc_codeset_from_keymap_name("1251_GB_RUS") == 2251, "1251_GB_RUS");
        CHECK(kmc_codeset_from_keymap_name("1251_GB1_RUS") == 2251, "1251_GB1_RUS");
        CHECK(kmc_codeset_from_keymap_name("1251Q_US_RUS") == 2251, "1251Q_US_RUS");
        CHECK(kmc_codeset_from_keymap_name("T\xfcrk\xe7" "e") == 12, "Turkce latin-1");
        CHECK(kmc_codeset_from_keymap_name("Turkce") == 12, "Turkce");
        CHECK(kmc_codeset_from_keymap_name("slo-d") == 5, "slo-d");
        CHECK(kmc_codeset_from_keymap_name("slo") == 0, "slo");
        CHECK(kmc_codeset_from_keymap_name("e") == 0, "e (cat)");
        CHECK(kmc_codeset_from_keymap_name("br3-ABNT2") == 0, "br3");
        CHECK(kmc_codeset_from_keymap_name("f") == 0, "f");
        CHECK(kmc_codeset_from_keymap_name("Greek") == 10, "Greek");
        CHECK(kmc_codeset_from_keymap_name("tr") == 12, "tr");
        CHECK(kmc_codeset_from_keymap_name("Polska") == 5, "Polska");
        CHECK(kmc_codeset_from_keymap_name("trx") == 0, "trx");
        CHECK(kmc_codeset_from_keymap_name("pol") == 0, "pol");
        {
            static const char *latin1[] = { "br", "br2", "br3-ABNT2", "e", "cdn",
                "ch1", "ch2", "d", "dk", "f", "gb", "i", "la", "n", "po", "s", "usa2" };
            for (i = 0; i < sizeof(latin1) / sizeof(latin1[0]); i++)
                CHECK(kmc_codeset_from_keymap_name(latin1[i]) == 0, "%s", latin1[i]);
        }
        CHECK(kmc_codeset_from_keymap_name(NULL) == 0, "NULL");
    }

    printf("%s (%d failures)\n", failures ? "FAILED" : "all tests passed", failures);
    return failures ? 1 : 0;
}
