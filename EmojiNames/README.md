# EmojiNames

Finds the most likely emojis from the first letters of a word, and the name of
an emoji. `emojinames.h` is the API, `index/*.emojidx` the data, one per language
(file format version 2: emojis are UTF-8 strings, so sequences such as 🧑‍🎤,
🇫🇷 or 1️⃣ are in the index; skin tone variants are not, EmojiGear offers them).

Rebuild the indexes after editing `data/popularity.txt` or `data/extra_<lang>.txt`
(needs python3-fonttools):

    tools/mkemojinames.py --cldr data/cldr --font ../Fonts/NotoColorEmoji32.ttf \
                          --out index en fr es de it pl sv da nl no pt el ru tr

`data/cldr` holds the Unicode CLDR 49.0.0 source files, downloaded by
`tools/fetch_cldr.sh data/cldr en fr es de it pl sv da nl no pt pt-PT el ru tr`.

The languages are those of the EmojiGear catalogs, `../catalogs`. `pt` is
European Portuguese (`pt-PT` completed by `pt`), `no` Norwegian. Danish has no
flags in CLDR 49: their names are made from its country names.

A Greek or Russian index is only searched with letters of its alphabet, given by
byte 47 of the file. To add another alphabet: `ALPHABETS` in `mkemojinames.py`,
then `--fold-header emojinames_fold.h` and `foldLetter()` in `emojinames.c`.

Test on the PC:

    cmake -S . -B build && cmake --build build
    build/testemojinames index/en.emojidx hear singer france ❤ 🧑‍🎤
    tests/check_index.py build/testemojinames index/*.emojidx

The indexes are derived from Unicode data: ship `LICENSE-UNICODE.txt` with them.
