# Character ID Fix: development notes

Its files are named `CharacterIDFix` (`CharacterIDFix.dll`, `.ini`, `.log`); the repository is `skse_charidfix`.

## What it does

Skyrim groups saves by a **character ID**: the hex part of a save's file name (`Save12_1A2B3C4D_...`, `Autosave3_1A2B3C4D_...`). The game's Load menu shows one entry per ID.

When the race menu closes and its name prompt is confirmed, the game gives the player a **new** ID. That is right for a new game's character creation. But it also happens when the menu is opened during play with the `showracemenu` console command (or a mod's spell or script that calls `Game.ShowRaceMenu()`). So changing your look mid-playthrough splits the character in two: older saves under the old ID, every later save under a new one. That's a long-standing complaint (forum threads from 2019 to 2025, see below), and players live with it or avoid the full menu.

This SKSE plugin puts the character's ID back after the game's handler runs, so the saves stay together. It does this only when the plugin knows which character is in play. A new game's character creation still gets its new ID.

It doesn't need RaceMenu. The ID change is the game's own behaviour, in the vanilla menu as well; RaceMenu only replaces that menu's interface.

## Where it comes from

This is the `bKeepCharacterAfterRaceMenu` fix from Character Select 1.1.0 ([source](https://github.com/mattski5543/skse_charselect), [Nexus](https://www.nexusmods.com/skyrimspecialedition/mods/198132)), split out as a standalone mod for players who don't want the lobby. In Character Select it was checked in game on 1.7.104 in three cases:
- after a load, before any save;
- after a save;
- a new game.

In the first two, the next save kept the character's ID. In the new game, the character got a new one, as it should. Character Select users report it working on 1.5.97 and 1.6.x as well.

The code here is that fix without the lobby: the same hook and the same rule, minus Character Select's setting and its "the lobby is idle" check. Character Select's `docs/DEVELOPMENT.md` has the same engine facts under "The character ID" pitfall.

**Keep the two in sync.** Character Select keeps its own copy of the fix, so its players never need both mods. A change to `IdToKeep` or to how the character in play is tracked (`src/CharacterId.cpp` here; `src/CharacterId.cpp` and `src/core/CharacterId.cpp` there) goes into both. The differences on purpose: there, the setting and the lobby check; here, nothing else.

## Code layout

| File | Role |
|---|---|
| `src/main.cpp` | The log (info, or everything with `bDebugLog`; every line flushed; `SKSE::Init(..., {.log = false})`, or CommonLib truncates the log), the settings, and passing SKSE's messages and the main menu's opening to `CharacterId`. |
| `src/CharacterId.*` | The hook, the character in play from save names, and the log lines. |
| `src/Config.*` | Reads `CharacterIDFix.ini`. |
| `src/Util.h` | `Guarded`: every entry point from the game runs through it, so an exception is logged instead of ending the game. |
| `src/core/CharacterId.*` | `IdToKeep`, the rule. |
| `src/core/SaveName.*` | Reading the ID from a save's name; writing it as the game does. |
| `src/core/Settings.*` | The settings and their parser. |
| `tests/` | Catch2 tests for everything in `src/core/`. |

`src/core/` is free of the game and of logging (it returns what to log), so the tests run without Skyrim.

## Engine facts

- **The ID** is `RE::BGSSaveLoadManager::currentCharacterID` (a `std::uint32_t`). It only names and groups saves: nothing in a save's contents depends on it.
- **Where it changes:** `BGSSaveLoadManager` is a `BSTEventSink<RaceSexMenuEvent::NameChangedEvent>`. Its `ProcessEvent` is entry 1 of the save manager's **second** vtable (`RE::VTABLE_BGSSaveLoadManager[1]`), and it makes the new ID. The event fires when the race menu's name is confirmed, as the menu closes: in a new game's character creation, and when `showracemenu` closes during play.
- **What doesn't change it:** the face-only sculptor (the game's face-only race menu mode, as used by "A Change of Face") asks no name and keeps the ID.
- **After a load** (seen on 1.7.104): `currentCharacterID` isn't the loaded save's at first. It's **0** after the session's first load, and still the **previous character's** after loading another one from the main menu. The game sets it to the loaded save's ID a little later, without a save (seen set by the time the race menu was opened, 15 to 35 s after the load). So the game itself can't say which character is in play straight after a load. The plugin takes the character from the names of the saves loaded and made. A race menu opened while the game still has the previous character's ID isn't kept (the rule leaves another character's ID alone): it fails safe, as the game's own behaviour.
- **The display ID** (`displayCharacterID`, which the Load menu may list saves by): the loaded save's ID straight after a load. The name handler sets it to `FFFFFFFF`, and the next save sets it back to the character's ID. The Load menu still lists the character's saves in between (checked in game), so the plugin doesn't write it.
- **The vtable entry** has Address Library IDs for SE, AE and VR in CommonLibSSE-NG (`Offsets_VTABLE.h`), so one DLL covers 1.5.97 and 1.6/1.7. VR is out of scope for now.

## Design (decided)

- **Hook:** `REL::Relocation<std::uintptr_t>{ RE::VTABLE_BGSSaveLoadManager[1] }.write_vfunc(0x1, &OnNameChanged)`, at `kDataLoaded`. The wrapper:
  1. reads the game's ID (`before`);
  2. calls the original;
  3. reads it again (`after`);
  4. asks `IdToKeep`.
  The whole thing is wrapped so no exception reaches the game. Chaining is safe: if another plugin wraps the same entry, each calls the one it replaced.
- **The known character**, from save names only:
  - `kPreLoadGame`: remember the loading save's ID as pending;
  - `kPostLoadGame`: if the load succeeded, the pending ID becomes the known one; if it failed, no character is known (the game may not be in the one from before any more);
  - `kSaveGame`: the saved name's ID becomes the known one;
  - `kNewGame`, and the main menu opening (a `MenuOpenCloseEvent` for `RE::MainMenu::MENU_NAME`): forget it. Not the pending load: if the main menu's event comes after a load has started (a mod that loads a save at startup), that load still sets the character.
  Forgetting at the main menu is needed, not a precaution: a game started with `coc` from the main menu (as Character Select's lobby does) sends no `kNewGame` (seen on 1.7.104). The hook is only installed once the main menu listener is in place. All of this sits under a mutex: SKSE messages, the menu event and the hook can come from different threads.
- **The rule** (`IdToKeep(known, before, after)`, game-free, with tests). Put the known ID back only when **all** of these hold:
  - a character is known, and its ID isn't 0;
  - the handler changed the ID (`after != before`);
  - the new ID isn't already the known one;
  - the ID before was the known character's, or 0 (not set yet after a load).
  Any other `before` is another character's, so it isn't ours to replace. Character Select's version also takes its setting and "the lobby is idle"; neither is needed here (see With Character Select installed).
- **A save name with no ID** (a custom save made with the console `save <name>`):
  - *made:* the known character stays as it was;
  - *loaded:* no character is known until the next normal save, so the race menu before that still makes a new character. A known limitation: such a name says nothing about the character.
- **The display ID:** the save manager also has `displayCharacterID`, which may be what the in-game Load menu filters by. It isn't written; the debug log shows it before and after each name confirmation, to check in game that the Load menu still shows the character's saves.
- **Renaming in the prompt** still keeps the ID: it's the same playthrough.
- **Not done, on purpose:**
  - *Grouping by name instead of by ID.* It would merge different playthroughs with the same name, which is why the game groups by ID.
  - *Merging characters split before installing.* Nothing recorded which IDs belong together.
- **Logging:** a log file in the SKSE log folder (`SKSE::log::log_directory()`), which never prints the Windows user name.
  - At info: the hook installed, and one line each time an ID is kept ("kept character X after the race menu (the game had made it a new character, Y)").
  - At debug, behind `bDebugLog`: the known character at each load and save, and the before/after IDs at each name confirmation.

## With Character Select installed

Both plugins wrap the same entry. The one installed second calls the first, the first puts the ID back, and the second then sees `after == known` and does nothing. So running both is harmless. Character Select's lobby never triggers a keep: its game starts from the main menu, where the known character was just forgotten, and saving is blocked there.

So the two mods work together, and neither needs the other: Character Select keeps its own fix, so its players don't need this mod as well, and nothing changes on its side. With both installed and Character Select's `bKeepCharacterAfterRaceMenu = 0`, this mod still keeps the ID: installing it is asking for that.

## Existing fixes (checked 2026-11-16)

No other mod or plugin fixes this:
- **A Change of Face** ([Nexus](https://www.nexusmods.com/skyrimspecialedition/mods/10508)): a workaround. It opens the face-only menu, so race and sex can't change.
- **Savefile Grouping Fix** ([Nexus](https://www.nexusmods.com/skyrimspecialedition/mods/131212)): a different bug. Saves made with a custom name (the console `save`, SKSE's `SaveGame()`) land in "Show All Saves".
- **Skyrim Save System Overhaul 3 (SKSE)** ([Nexus](https://www.nexusmods.com/skyrimspecialedition/mods/176819)): writes that mod's per-character config files. It doesn't touch the ID.
- **RaceMenu** ([Nexus](https://www.nexusmods.com/skyrimspecialedition/mods/19080)): its source never references the save manager or this event.
- **Code search on GitHub:** finds `BGSSaveLoadManager`'s `NameChangedEvent` sink only in copies of CommonLib's header, so no plugin hooks it.
- **Forum threads describing the problem, none with a fix:** [2019](https://forums.nexusmods.com/topic/7141786-racemenu-saves-games-under-new-character-slot-is-there-a-solution), [2021](https://forums.nexusmods.com/topic/11193403-skyrim-se-keeps-creating-new-save-whenever-i-finish-racemenu-editing), [2025](https://forums.nexusmods.com/topic/13519429-game-create-new-character-after-use-showracemenu-technically/), [LE-style saves](https://forums.nexusmods.com/topic/9003183-is-there-any-way-to-get-the-old-save-system-back-from-le).

## Build

Same toolchain as Character Select:
- Visual Studio 2026 and vcpkg (`VCPKG_ROOT`), with the `x64-windows-static-md` triplet (`CMakePresets.json`, `vcpkg-configuration.json`, copied as is);
- CommonLibSSE-NG as a submodule at `extern/CommonLibSSE-NG`, pinned to v12.1.0 (`8ffc2b74af015f837de53cc02b0cb470a15678e4`, the `ng` branch of https://github.com/alandtse/CommonLibSSE-NG.git);
- Catch2 for the tests;
- `vcpkg.json`: catch2, spdlog, and what CommonLib itself needs (directxtk; rapidcsv, which its CMake looks for).

```
cmake --preset vs2026
cmake --build --preset release
ctest --preset release
```

Keep Character Select's path trimming in `CMakeLists.txt` (`/d1trimfile`, `/pathmap`, `/PDBALTPATH:%_PDB%`), so no build-machine path ends up in the DLL. Also keep the stripped public PDB that ships next to the DLL, so crash loggers can name its functions. **The PDBs (full and stripped) still list the object files and libraries by their build folder,** so a build to publish comes from a folder whose path holds no personal names (a `subst` drive, for example), and its zip is checked for the user name before upload.

**Versions:** `project(VERSION)` in `CMakeLists.txt` only moves for a release. Test builds add a beta number (`CHARIDFIX_BETA`, e.g. `b1`), which goes in the zip's name and the log.

**Package:** the build writes `dist/CharacterIDFix-<version>.zip` (`-debug` added for a Debug build) with:
- `SKSE/Plugins/CharacterIDFix.dll`, `CharacterIDFix.pdb` (stripped: function names, so crash loggers can name ours) and `CharacterIDFix.ini` (from `dist-files/`);
- `SKSE/Plugins/CharacterIDFix/LICENSE.txt` and `THIRD_PARTY_NOTICES.txt`, which the GPL asks for with the binary. They're in a folder of their own, so they never clash with another mod's `LICENSE.txt` in `Data`.

No installer is needed.

## Tests

- **Unit** (`build\RelWithDebInfo\CharacterIDFixTests.exe`, or `ctest --preset release`):
  - `IdToKeep`, ported from Character Select's tests without the lobby and setting cases;
  - reading the ID from save names: `Save`/`Autosave`/`Quicksave`, the `.ess` suffix, custom names without an ID, and IDs that aren't 8 hex digits;
  - the INI parser, and the shipped `CharacterIDFix.ini` parsing without warnings.
- **In game** (the maintainer runs these; the log should show each result):
  1. **Baseline, without the plugin:** load, `showracemenu`, confirm, save. The new save has a different ID. That's the bug.
  2. **Load, then race menu straight away:** load a save, `showracemenu` before saving, confirm, save. Same ID as the loaded save. (The game's ID was 0 here.)
  3. **Save, then race menu:** save, `showracemenu`, confirm, save. Same ID.
  4. **Rename** in the prompt: same ID.
  5. **New game:** character creation gives a new ID. Same with an alternate-start mod's race menu at the start.
  6. **Switch characters:** load character A, go back to the main menu, load B, `showracemenu`. B's ID, never A's.
  7. **Load from in game:** playing A, load one of B's saves from the pause menu, then `showracemenu` before saving. B's ID. The debug log shows whether the game's ID was 0 after this load too.
  8. **Quicksave or autosave, then the race menu:** same ID.
  9. **The Load menu straight after the race menu,** before saving: the character's saves are still listed under them (see the display ID in the debug log).
  10. **A custom save:** `save Test`, load it, `showracemenu`: a new ID, as the game does (the known limitation), and nothing logged as kept.
  11. **The face-only menu:** no change, and nothing logged as kept.
  12. **With Character Select installed:** one character in its lobby and in the Load menu. Once more with its `bKeepCharacterAfterRaceMenu = 0`: still kept, by this mod.

## Decided

- **Settings:** only `bDebugLog`. Uninstalling is the off switch. Beta builds ship it on; a release ships it off.
- **Player-facing text** (README, Nexus page): short and plain, for non-native English speakers.
