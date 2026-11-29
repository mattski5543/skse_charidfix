# Character ID Fix

![Before: the same character listed three times after showracemenu. After: listed once.](docs/images/cover.png)

An SKSE plugin for Skyrim Special Edition and Anniversary Edition.

**Download:** [Nexus Mods](https://www.nexusmods.com/skyrimspecialedition/mods/201086), or the [GitHub releases](https://github.com/mattski5543/skse_charidfix/releases).

When you change your look during play with the full race menu (the `showracemenu` console command, or a mod that opens it), the game makes you a new character. Your next saves show up as a second character in the Load menu, apart from your older ones.

With this mod you stay the same character. Your new saves go with your old ones.

- A new game still makes a new character, as it should.
- It works with the game's own race menu and with [RaceMenu](https://www.nexusmods.com/skyrimspecialedition/mods/19080).
- Characters that were split before you installed it stay split. The game doesn't record which ones belong together.
- Your saves don't change. The fix only decides which character the next save belongs to.

## Requirements

- [SKSE](https://skse.silverlock.org/)
- [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)

Skyrim 1.5.97 and 1.6 or later. Not Skyrim VR.

## Install

Install from [Nexus Mods](https://www.nexusmods.com/skyrimspecialedition/mods/201086) with your mod manager. To turn the fix off, uninstall it.

## With Character Select

[Character Select](https://www.nexusmods.com/skyrimspecialedition/mods/198132) has the same fix built in, so you don't need both. Having both is fine.

## Settings

`SKSE\Plugins\CharacterIDFix.ini` has one setting:

| Setting | Default | What it does |
|---|---|---|
| `bDebugLog` | `0` (test versions: `1`) | `1` writes a detailed log, for reporting a problem. |

## Reporting a problem

Set `bDebugLog = 1`, play until the problem happens, and include `CharacterIDFix.log` from `Documents\My Games\Skyrim Special Edition\SKSE` (`Skyrim Special Edition GOG` for the GOG version). Each time the fix keeps your character, the log says so.

## For developers

See [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md).

## Credits

Made by **portalfl0w**. Built on [CommonLibSSE-NG](https://github.com/alandtse/CommonLibSSE-NG). Thanks to the SKSE team.

Claude Code and Opus 5.5 were used in the creation of this mod.

Released under the [GNU GPL, version 3 or later](LICENSE), because CommonLibSSE-NG is. Source code: https://github.com/mattski5543/skse_charidfix You're free to use, change and share it, as long as what you share stays under the same licence with its source available. The licences of the libraries built into the DLL are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt), and both files come with the download.
