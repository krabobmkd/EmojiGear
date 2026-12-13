# Emoji search: what is done, what is next

Goal: type the start of a word in the small field of the status bar, see the 8
most likely emojis, insert one in the main text.

## Done

- `EmojiNames/`: index generator, search library, indexes for en fr es de it pl.
  Compared with a brute-force search on the PC. Compiles for Amiga, **never run
  there**, speed not measured.
- `EmojiGear/egemojisearch.c/.h`: the one-line editor in the status bar and who
  gets the keys. Tested OK on OS3.2 and OS3.9. Keep these rules: Return, Escape
  or a click elsewhere give the keyboard back to the main editor; menus,
  F keys and the emoji box always act on the main editor.

Nothing of this was committed when these notes were written (2026-12-13).

## Next 1: search when typing (no new gadget needed to try it)

- `EmojiGear/CMakeLists.txt`: `add_subdirectory(../EmojiNames ...)` and link
  `emojinames`. Its CMakeLists also builds `testemojinames`, a shell tool: run
  it first on the Amiga to check loading and speed.
- Load on first use, once, and keep it: `EmojiNames_Load()`. Free it in
  `exitclose()`. File name from the locale language, else `en.emojidx`. Where the
  files go is to decide (`PROGDIR:` something). If it can't load, remember it and
  don't retry at each key: the field just shows nothing.
- In `EgEmojiSearch_HandleBoopsiMessages()`, **after** the `RefreshGList()`:
  typed keys are only applied to the text when the gadget is drawn.
- Read the text as `EgSearchBox_GetUTF8SearchString()` does: set
  `UTED_LineTextToGet` to 0, then get `UTED_LineUTF8TextBuffer`. Don't keep the
  pointer. Search only if the text changed: cursor moves send messages too.

```c
EmojiNameMatch m[8];
int n = 0;
if (letters >= EMOJINAMES_MIN_LETTERS)   /* letters, not bytes: accents */
    n = EmojiNames_Search(index, text, strlen(text), m, 8);
/* m[i].codepoint: to UTF-8, then add U+FE0F if m[i].needsFE0F
 * EmojiNames_GetName(index, m[i].codepoint): its name, or NULL */
```

  Words only: a space, a digit or any non-latin letter gives 0 result.
- Return (`UTEDN_EnterPressed`): insert the first emoji in `app->textEditorObj`
  with `UTED_InsertText`, clear the field (`UTED_Text`, ""). The gadget already
  gives the keyboard back by itself.

## Next 2: a gadget to show and click the results

A small private BOOPSI class in EmojiGear: one row of up to 8 emojis.

- Model: `EmojiGrid` in `EmojiGear/emojibox.c`, without headers and with 1 row.
  Same click logic: GM_GOACTIVE finds the cell, button release returns
  `GMR_NOREUSE | GMR_VERIFY`, the window gets WMHI_GADGETUP, then GetAttr of the
  clicked index.
- Attributes: the results [IS] (copied in the instance: the search array is
  temporary), clicked index [G]. Free ID: 1349.
- Draw only from our own task: like EmojiGrid, if `FindTask(NULL) != myTask`,
  set a flag and signal SIGBREAKF_CTRL_F, then refresh from the main loop.
  Don't reuse EmojiGrid's flag, it is for the other window.
- Bind the screen with `URPDC_SetDrawScreen()` before asking for font metrics.
- Keep its width and height constant, so that the layout never changes while
  typing. Ignore clicks on empty cells and releases out of the gadget
  (EmojiGrid accepts those).
- A click on an emoji does the same as Return, with that emoji. Clicking takes
  the focus from the field, so typing then goes to the main editor, as wanted.
- Optional: show `EmojiNames_GetName()` of the first emoji in the status message.

**To decide:** where it goes. Proposed: in the status bar, in place of the status
message while there are results. Other idea: a popup above the field (bigger
emojis and names, but one more window to manage and keep from taking the focus).

## Next 3: packaging

- `make_installer_pkg.sh` and `Installer/Install`: add `index/*.emojidx` and
  `LICENSE-UNICODE.txt`. Say it in `EmojiGear.guide`.

## Later

- `data/popularity.txt` is a hand-made guess: tune it with real use.
- `data/extra_<lang>.txt` only exists for English.
- Flags, families and skin tones: need sequence (GSUB) support in
  utf8rastport.library first.
- Remember the emojis picked by the user and show them first.
