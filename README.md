# Hero of the Arena

**The Stolen Dawn** is a single-player action campaign for Windows x64, built with C++17 and SFML 2.5.1. The Ember King has stolen the sun. Choose one of six heroes, recover two seals and fight your way into Ash Castle.

[Build and run](#build-and-run) · [Controls](#controls) · [Türkçe oyun rehberi](demo/README.md)

![The Fire Knight unleashes a flame burst against the Demon Slime and two Nightwings in the Moonlit Forest](screenshots/campaign-forest.png)

## The campaign

Start in the **Moonlit Forest**. Clear three waves to open **Crystal Pass**, then take the second seal to **Ash Castle**. The gold gate marks your next fight. Press **Enter** to walk to it and press **Enter** again to enter.

| Choose a hero and difficulty | The story and controls |
| --- | --- |
| ![Hero selection with difficulty and language settings](screenshots/campaign-menu.png) | ![Opening narration and the combat key guide](screenshots/campaign-story.png) |
| **Follow the open route** | **Spend gold between stages** |
| ![An open chest awards 12 gold while the next two gates remain locked](screenshots/campaign-route.png) | ![The traveling merchant offers weapon, armor and potion upgrades](screenshots/campaign-market.png) |

Each chest pays **12 gold** once per run. Spend your gold after the first two stages. A weapon upgrade adds 6 damage, armor reduces incoming damage by 4 per level, and a potion restores up to 40 HP. A defeat lets you retry the current stage with your starting gold and potions. Closing the game ends the run.

| Crystal Pass | Ash Castle |
| --- | --- |
| ![The Leaf Archer lines up a shot as the Frost Guardian prepares a ground attack](screenshots/campaign-pass.png) | ![The Blade Keeper faces the Ember King as a meteor targets a marked area](screenshots/campaign-castle.png) |

Watch the warning bar above an enemy. **Dodge** means move out of the marked area. **Jump** means a shockwave is coming along the ground. Guard just before impact to prevent damage and recover energy.

## Controls

| Action | Key or mouse input |
| --- | --- |
| Choose hero, difficulty, menu language | **A/D**, **R**, **T** on the title screen |
| Move, jump, drop through a platform | **A/D** or **←/→**, **Space**, **S** |
| Light attack, heavy attack | **Q**, **W** |
| Guard, special ability | **E**, **R** (60 energy) |
| Dash, drink a potion | **Shift**, **H** |
| Aim and fire as the Leaf Archer | Hold the left mouse button, aim and release |
| Buy a weapon upgrade, armor or potion | **1**, **2**, **3** at the merchant |
| Continue, pause, return to title | **Enter**, **Esc**, **B** while paused |
| Replay narration, toggle sound | **N** during a story scene, **M** anywhere |

Menus and story text are available in Turkish, English and German. Narration and occasional battle lines are in English.

## Build and run

Use 64-bit Windows, Git and [w64devkit x64](https://github.com/skeeto/w64devkit/releases/tag/v2.12.1). Extract the toolchain and adjust the compiler path below if needed. Run these commands in PowerShell.

```powershell
git clone --branch demo/monster-campaign https://github.com/alperrkilic/HeroOfTheArena.git
Set-Location HeroOfTheArena
.\demo\build.ps1 -Compiler 'C:\w64devkit\bin\g++.exe' -Test
& '.\bin\Hero of the Arena.exe'
```

The build produces **one game executable**. Keep `bin` and `demo` together. The game loads its DLLs, font, music, voices and guardian animations from these folders. The repository includes the SFML headers, libraries and runtime DLLs.

The screenshots use optional hero animations from the original game. A fresh clone uses the built-in knight sprite for all six heroes. Each hero keeps their own abilities and voice. See the [asset notes](demo/README.md#görseller-ve-ses) for the optional folders.

For a debug build, add `-DebugBuild` to the build command. To generate four local previews and check the route, rewards and audio, run the following command after building.

```powershell
Start-Process '.\bin\Hero of the Arena.exe' -ArgumentList '--preview' -Wait -PassThru
```

A successful preview exits with code 0. The images are written to `bin/preview0.png` through `bin/preview3.png`.

## License and assets

See the [GNU GPL v3 license](LICENSE) for the project code. The [campaign guide](demo/README.md#karakter-sesleri) credits the voice recordings and describes the edits. The [guardian animations](demo/README.md#bölge-muhafızları) and [Pixelify Sans font](demo/OFL.txt) have separate licenses.

<details>
<summary>Original turn-based game assets</summary>

The original game source remains in [src](src). Its artwork and audio references are listed below.

* [Character Audios](https://dillonbecker.itch.io/sdap)
* [Chierit Elemental Characters and NPC's](https://chierit.itch.io/)
* [Background Image](https://edermunizz.itch.io/free-pixel-art-hill)
* [Music Pack](https://ansimuz.itch.io/action-music-pack-1)
* [Image Shields](https://shields.io)
* [Heart for UI](https://swooshwhoosh.itch.io/heartsui)
* [UI table asset](https://henrysoftware.itch.io/pixel-interface)
* [Main Menu Font](https://lana-ro.itch.io/sra-free-pixel-font-pack)
* [Main Menu Header Font](https://pixel-salvaje.itch.io/free-font-for-pixelart-titles)
* [Character Menu Cards](https://opengameart.org/content/pixel-card-assets)
* [Demon Slime Boss](https://chierit.itch.io/boss-demon-slime)
* [Frost Guardian Boss](https://chierit.itch.io/boss-frost-guardian)

</details>
