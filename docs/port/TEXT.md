<!-- Published copy of the working note port/TEXT.md (privacy-scrubbed and regenerated): do not edit it here. -->

# PC wording (round T1)

Round T1 (2026-12-04). The PS2 game's text names PS2 hardware: the memory card and its slots, a warning not to reset
or switch off the console, the START button. On the PC the saves are a folder (SAVE.md) and the title takes any key, so the
port shows PC wording instead. **Classic** (`classic = 1`) shows the original text and keeps the title's Start or
Cross.

The original strings are game data (the user's disc). This file lists only string ids, where each one shows and the
PC text. Scratch tools dump the disc's text for an audit; nothing from it is committed.

## How the game looks text up

- **Files.** `DATA/LOCALE/*.LOC`, one set per language: `cmn` (common), `fe` (front end), `cr` (credits), `ov`
  (in game), `tos` (online terms), with the suffix `amer` / `fren` / `grmn` / `span`. The NTSC-U disc has only the
  `amer` (English) files. `gLocaleFilenames` lists all 20.
- **Format.** Chunks: `LOCH` (header; the `LOCL` chunk's offset), `LOCT` (a table of {hash, index} sorted by hash),
  `LOCL` (the count, then offsets to UTF-16 strings). In a string, `\` breaks a line (`gUSTRBackSlash`) and the
  memory-card terms use no-break spaces.
- **Keys.** A string's key is `GetHashValue32` of its id (`kT_MEMFECheckingCardPS2`). The code passes ids as
  literals; the UI layouts (`DATA/UI/*.LUI`) store the hashes of their texts' ids. About half the hashes in the
  files have an id the ELF or the layouts name; the others are listed here by hash.
- **Lookup.** Every text goes through `cFELocale::getStringByHash` (src/util/locale.cpp; 174 call sites, both
  `RETAIL_VTABLES` forms). It searches the loaded files of the current language and returns a space when none has
  the key. Only the credits scroll reads by index. `cUIText` copies the string when it builds its lines and keeps
  the id, so `setCached(0)` makes a widget look it up again.

## The PS2 strings (English)

Reach: **PC** shows on the PC; **rare** on the PC only after a disk or permission error, or a crash during a save;
**no** cannot happen on the PC (the folder card is always inserted, formatted and has room: SAVE.md); **online**
(off on the host).

### Boot check, save, load

| Id | Where | Reach | PC text |
|---|---|---|---|
| `kT_MEMFECheckingCardPS2` | the boot check (black screen); the popup before every save and load (FE, in game) | PC | Checking for save data. |
| `kT_MEMOVSaveSavingPS2NGC` | the popup while saving | PC | Saving game data. Do not close the game. |
| `kT_MEMOVLoadingPS2NGC` | the popup while loading | PC | Loading save game data. |
| `kT_MEMDeletingPS2` | the in-game save overlay while it deletes (`cMCOverlayManager`; the FE's overwrite shows the saving popup throughout) | PC | Deleting game data. Do not close the game. |
| `kT_MEMMemDevicePS2` | the device header above the save list ("Save game", "Load game", ...) | PC | Save data |
| hash `0x04B4FB09` | Save/Load's help line for Load replay (FE.LUI) | PC | Load a saved replay. |
| `kT_MEMFreePS2` | the free space by the device | PC | (kept: the folder card's 8 MB budget is real) |

The PC texts drop the slot number (`%s`) and have no specifiers left, so the game's arguments go unused (its
`sprintf1` ignores extra arguments, as C's does).

### Corrupt data and errors

| Id | Where | Reach | PC text |
|---|---|---|---|
| `kT_MEMOVGameCorruptPS2` | load: the save is corrupt (SAVE.md: a crash during a new save) | rare | Load failed. Save game data appears to be corrupt. |
| `kT_MEMCorruptSavePS2` | save over a corrupt save | rare | Save game data appears to be corrupt. Do you want to overwrite the corrupt file? |
| `kT_MEMOVSaveFailed` | save error (FE, in game) | rare | Save failed. An error occurred while saving game data. |
| `kT_MEMOVLoadFailedPS2NGC` | load error | rare | Load failed. An error occurred while loading save game data. |
| `kT_MEMOVDeleteFailedError` | delete error | rare | Delete failed. An error occurred while deleting game data. |
| `kT_MEMOVNotDetectedPS2` | an absent device: its label, the invalid-card popup | rare (port 1 is empty unless `SSX3_MC1=1`; the FE does not offer it) | Save data is not available. |
| `kT_MEMNoCardsPS2` | the "no cards" text box of the save screens | rare (likewise) | Save data is not available. |

### Title

| Id | Where | Reach | PC text |
|---|---|---|---|
| hash `0x05678C5E` | the title's prompt ("tReal", FE.LUI) | PC | Press any button (keyboard last used: Press any key) |

### Left alone

- **Cannot happen on the PC:** formatting (`kT_MEMFormatCardPS2`, `kT_MEMFormattingPS2`, `kT_MEMOVFormatComplete`,
  `kT_MEMFEFormatFailed`, `kT_MEMOVNotFormattedPS2`), no card or no room at start (`kT_MEMFENotDetectedStartUpPS2`,
  `kT_MEMNoSpaceStartPS2`, `kT_MEMFETooBigPS2`), a card changed or removed (`kT_MEMDifferentMemcardPS2`).
- **Online:** the EA account and network-configuration saves (`kT_MEMOnlineCorruptPS2`, `kT_MEMOnlineTooBigPS2`,
  `kT_MEMFENotDetectedFile`, `kT_MEMFENotDetectedSize`, `kT_MEMFECorruptPS2`, `kT_MEMOVDamagedDataPS2`,
  `kT_POPUPCMNCardRemoved`, `kT_POPUP204SaveAccount`, `kT_POPUP211Congratulations2` and unnamed account popups), the
  network adaptor (`kT_POPUP200Connect`, `kT_POPUP200Dialtone`, `kT_POPUP200ISPFail`,
  `kT_POPUP200WarningCommProblem`, `kT_POPUP200DifferentPS2`, the adaptor's name in the network setup) and the
  `tos` file's terms of service.
- **Not referenced** (no id found in the ELF or the layouts): a second title-prompt variant, a
  controller-port disconnect message, and unnamed variants of the format, save-failed and no-card texts.
- **Not PS2 wording:** the button names in hints (JUMP, BOOST: K1's icons), Vibration, the widescreen help.
- **`kT_MEMAutosaving`** (the autosave's text) is in none of the disc's files, so it shows a space on the PS2 too.

The PC texts keep each original's style: sentences with a period in the popups, no period in the header and the
title's prompt.

## The override (pc/text.cpp)

- **Hook.** `locale_text` in `cFELocale::getStringByHash`, inside its `mDisplayMode == 0` branch:
  `if (PC_HOOK_HANDLED(locale_text, mLanguage, key, &pcText)) return pcText;`. The PS2 object is identical
  (hcmp1); on the PS2 the line folds away.
- **Table.** Per language, {id or hash, UTF-8 text}. Built once into UTF-16 (the game's form) and sorted by key, with
  the keys' range kept: most lookups end at the range test, the rest at a binary search of 14 entries. The setting
  is read again only when `PlatSettingsGeneration` changes.
- **Settings.** `pc_text` (1; `classic` = 1 gives 0). English only: other languages keep the game's text.
- **A translation** is one more table of {id, text} (UTF-8, the same ids) in `kLanguages` for its `kOPTLANG_`
  value (French 1, German 2, Spanish 3: a PAL disc's files). An id it leaves out keeps the game's text.
- **The title's prompt** is "Press any key" when the prompts' family (`PcPromptFamily`, the setting
  `button_prompts`; auto: the device used last) is the keyboard, else "Press any button". pc/title.cpp marks the
  widget uncached when the family changes; `cUIText::render2D` looks the text up again just before it draws, so the
  switch shows in one frame, never a blank one.

## The title (pc/title.cpp)

The hook `title_update` in `cFEStateTitle::onUpdate` (setting `title_any_input`, 1; `classic` = 1 gives 0). Once the
title's menu has focus (`gTitleScreenDelay` 0) and the title is the top state, a fresh press other than Start or
Cross (the game takes those itself) holds Start on that player's pad for 6 samples (host/plat/anyinput.c, INPUT.md
"Any input on the title"), so the game's own Start path runs. The PS2's title takes Start or Cross (checked: Cross
continues, Triangle does not).

## Results (2026-12-04)

Fork 2b735c92 plus patches T1_01 / T1_02. Windows host, hidden, lockstep, `SSX3_AUDIO=null`, saves and settings in
scratch; frames at 16:9 (and 4:3 for the fit). Frames stay in the session scratch (`t1/runs`).

| Check | Result |
|---|---|
| boot check | "Checking for save data." on the black boot screen (frame 150) |
| title | "Press any key" with no pad (the keyboard's family), "Press any button" with an Xbox script; the switch both ways takes one frame, every frame drawn with text (frames 694..704, 792..802) |
| title continues | a key (`kb:` Triangle), a pad button (Square, Xbox type) and a scripted left click each reach the main menu by frame 1080; no input stays on the title |
| save (profile, slot 1) | header "Save data", then "Checking for save data.", "Saving game data. Do not close the game.", then the game's own save-complete popup |
| load | "Checking for save data.", "Loading save game data.", then the game's own load-complete popup |
| overwrite | the game's own overwrite question, then "Saving game data. Do not close the game." |
| Load Replay | header "Save data", help line "Load a saved replay." |
| a rare error | a profile with 400 bytes flipped: the boot autoload shows "Load failed. An error occurred while loading save game data." |
| 4:3 | the boot check, the title, the save popups and the error fit their boxes |
| classic | `classic = 1`: frames 0, 150, 840, 1620, 1890, 1950, 2010 and 6000 of the save route byte-identical to HEAD's; Triangle stays on the title. `pc_text = 0` alone: the boot check and the title byte-identical to HEAD's |
| gates | trap_check 0 (both images), cc_check as HEAD (0 fatal), override_check 0 findings (7 hooks), odr_check 0 new, classic_check identical (3000 ticks); PS2 objects identical (hcmp1: locale.cpp, ovstates.cpp) |
