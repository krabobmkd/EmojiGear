# Emoji search: what is done, what is next

Goal: type the start of a word in the small field of the status bar, see the 8
most likely emojis, insert one in the main text.

## Done

- `EmojiNames/`: index generator, search library, indexes for en fr es de it pl
  sv da nl no pt el ru tr.
  Compared with a brute-force search on the PC. Compiles for Amiga, **never run
  there**, speed not measured.
- `EmojiGear/egemojisearch.c/.h`: the one-line editor in the status bar and who
  gets the keys. Tested OK on OS3.2 and OS3.9. Keep these rules: Return, Escape
  or a click elsewhere give the keyboard back to the main editor; menus,
  F keys and the emoji box always act on the main editor.

- Search while typing, in `egemojisearch.c`: results are in
  `app->emojiSearch.matches[]`, best first, `matchCount` of them. Return inserts
  the first one and clears the field; with no result, the text stays. Compiles,
  **not tested on the Amiga yet** (2026-12-13).
- The index is loaded once, at the first search: `EmojiNames/<lang>.emojidx` in
  `PROGDIR:locale/`, then `LOCALE:`. The language is the first one of the Locale
  preferences that has an index, else English. With the setting "Also search
  English" (default on) and another language, the English index is loaded too and
  the results are mixed: F1 E1 F2 E2..., without doubles. If nothing loads, the field
  finds nothing and doesn't retry.
- Packaging: `make_installer_pkg.sh`, `Installer/Install` (to `LOCALE:`, or
  `<dest>/locale/` if there is no `LOCALE:`) and `EmojiGear.guide`.
- `EmojiGear/egstatusbar.c/.h`: one private gadget for the status text and the
  found emojis (0 to 8, best one at the right), so the layout never changes. The
  text stops where the emojis begin. Compiles, **not tested on the Amiga yet**
  (2026-12-13). Rules to keep:
  - Only the main task draws. GM_RENDER from another task sets a flag and
    signals CTRL_F, then `EgStatusBar_FlushPendingRender()` draws.
  - Input methods only send `ESBN_Pressed` / `ESBN_Clicked`. The main loop
    answers with `ESB_Pressed` (redraw) or inserts the emoji.
  - A click sends the codepoint, not the index: the results may have changed
    since. `GM_DOMAIN` must not depend on the text or the emojis.

## Next: test on the Amiga, OS3.2 and OS3.9

- Copy `index/*.emojidx` to `LOCALE:EmojiNames/` or `PROGDIR:locale/EmojiNames/`.
- `testemojinames LOCALE:EmojiNames/en.emojidx hear`: loading and speed.
- In EmojiGear: type `hear` in the field: the emojis appear over the status
  text. Return inserts the one at the right.
- Click an emoji: it is inserted, the typed word and the emojis stay (only
  Return clears them). Press one, move out, release: nothing must be inserted.
- With a background pattern in the ReAction preferences: the pattern must stay
  behind the status text and up to the emojis, also while typing.
- Ctrl+E and the menu Edit > Emoji Search: the field gets the keyboard, also
  right after Escape, and Escape/Return give it back.
- With a French Locale: `chat` then `hear` must both find emojis; then uncheck
  "Also search English" in the settings, also while emojis are shown.
- Resize the window (also very small), iconify and back, change the fonts while
  emojis are shown.

Optional: show `EmojiNames_GetName()` of the first emoji in the status message.

## Later

- `data/popularity.txt` is a hand-made guess: tune it with real use.
- `data/extra_<lang>.txt` only exists for English.
- Flags, families, ZWJ sequences: in the index since format version 2. Skin
  tones: offered by the status bar (tone strip), except for the sequences that
  take one tone per person (couples, kiss, people holding hands).
- Remember the emojis picked by the user and show them first.
