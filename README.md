# Iceborn Monster Info

[![Ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/imkyril)

Track current and maximum monster health. In Core dev.21 and later, choose Full, Compact or Numbers only under Monster health. Set scale and use Move HUD to position the indicator.

![Monster health panel with Kulu-Ya-Ku and Great Jagras. HUD preview with sample data.](assets/readme/hud-detail.png)

**0.1.0-dev.4 — DX11/DX12 beta.** Each Iceborn Monster Info ZIP includes [Iceborn Suite Core](https://github.com/EnzoAlzueta/IcebornSuiteCore) dev.22 and can be installed on its own. [GitHub releases](https://github.com/EnzoAlzueta/IcebornMonsterInfo/releases).

[Install](#install) · [Controls](#default-controls) · [Language](#language) · [Validation](#validation) · [Build](#build-and-contribute)

## Features

- Show a monster after its HP first drops.
- Keep separate rows for multiple monsters, including two of the same species.
- Adjust position, scale, visibility and foreground and background opacity.

## Install

Close the game. From Steam, choose **Manage → Browse local files**. Extract one ZIP into the folder containing `MonsterHunterWorld.exe` and keep the directory structure.

| Your setup | ZIP to use |
|---|---|
| Clean game folder with no root loader | Copy nativePC and the root xinput9_1_0.dll from the ZIP. |
| Stracker already loads plugins, or the suite bootstrap works | Copy only nativePC from the ZIP. |
| Adding a second tracker to this release | Copy only nativePC. The shared Core files match across this release. |

Keep any existing root loader, settings and hunt files. The standalone Damage Meter bootstrap loads only the meter. Running both mods requires a loader that also loads the suite adapter from `nativePC/plugins`. Keep newer shared files when adding an older package.

## Default controls

Open Settings (F6 by default), select Monster health, and click Health display or press Enter to cycle Full, Compact and Numbers only. Adjust Scale and use Move HUD (M) to position the indicator. Settings are saved automatically.


## When a bar appears

By default, a monster appears after an observed HP drop. Turn on Always show in quests to show available HP before damage in ordinary quests. Expeditions and the Guiding Lands use the damage-triggered mode.

## Language

The HUD follows the game language selected in Steam. Supported languages are English, Spanish, Portuguese, French, German, Italian, Japanese, Korean, Simplified Chinese, Traditional Chinese, Russian, Polish and Arabic. Latin American Spanish uses Spanish menus and its own game text. Monster names use the game's text. For example, Great Jagras appears as Gran Jagras in Spanish. To override detection, set Language under `[ui]` in `nativePC/IcebornSuite/user/core.ini` (for example, `Language=es-419`). Restart after editing the file.

## Requirements and limits

Monster Hunter: World / Iceborne on Windows x64, supported Steam executable build 421810, DirectX 11 or DirectX 12 (DirectX 12 requires Core dev.22 or later).

HP readings are sampled. A row's disappearance alone does not establish whether the monster was captured.

## Validation

Active-quest samples tracked Kulu-Ya-Ku and Tzitzi-Ya-Ku independently. In a build 421810 solo hunt with Core dev.18, the player confirmed the health bar responded to a hit.

With Core dev.19, the player confirmed that the health bar displayed Gran Jagras during solo quest 67106 with the game set to Spanish.

Isolated DX11 rendering tests covered all 13 interface languages and the Latin American Spanish variant.

## Troubleshooting and removal

Check `nativePC/IcebornSuite/user/core-dev5.log` for the supported build and loaded modules. Preserve `core.ini` and the Damage Meter settings, history and hunt archive.

To remove this version, close the game and remove `nativePC/IcebornSuite/modules/monster-info/0.1.0-dev.4/module.dll`. If older versions are installed, remove those module DLLs too to stop fallback. Keep Core for the other trackers.

To disable loading temporarily, set `monster-info=0` under `[modules]` in `core.ini` and restart. Set it back to 1 to re-enable.

## Build and contribute

Requires [IcebornSuiteCore](https://github.com/EnzoAlzueta/IcebornSuiteCore) in game. Run `build-panel.cmd` with Visual Studio C++ x64 and Python. The native fixture and synthetic replay are included. A local recording can optionally be added under `captures/<session>/survey.jsonl`.

Include your Core and module versions, loader, game language and reproduction steps in [bug reports](https://github.com/EnzoAlzueta/IcebornMonsterInfo/issues).

## License and notices

Iceborn Suite by Enzo. The shared runtime includes code from Iceborn Damage Meter (MIT) and MinHook (BSD 2-Clause). The package includes the third-party notices. CAPCOM owns the localized game text and the arena artwork in the gallery.

## AI disclosure

OpenAI Codex helped prepare the documentation and mod-page text. The preview uses the suite’s HUD renderer and sample data.
