# EmojiNames

Finds the most likely emojis from the first letters of a word, and the name of
an emoji. `emojinames.h` is the API, `index/*.emojidx` the data, one per language
(file format version 2: emojis are UTF-8 strings, so sequences such as 🧑‍🎤,
🇫🇷 or 1️⃣ are in the index; skin tone variants are not, EmojiGear offers them).

Rebuild the indexes after editing `data/popularity.txt` or `data/extra_<lang>.txt`
(needs python3-fonttools):

    tools/mkemojinames.py --cldr data/cldr --font ../Fonts/NotoColorEmoji32.ttf \
                          --out index en fr es de it pl

`data/cldr` holds the Unicode CLDR 49.0.0 source files, downloaded by
`tools/fetch_cldr.sh data/cldr en fr es de it pl`.

Test on the PC:

    cmake -S . -B build && cmake --build build
    build/testemojinames index/en.emojidx hear singer france ❤ 🧑‍🎤
    tests/check_index.py build/testemojinames index/*.emojidx

The indexes are derived from Unicode data: ship `LICENSE-UNICODE.txt` with them.
