Modern Weapon Behavior
======================

An all-in-one dependency for your weapon mods, featuring a plethora of new features to enhance Fallout 4's gunplay in 1st and 3rd person.

This repository holds the source code of the F4SE plugin (`MWB.dll`). The behaviors, animations, scripts and interface files come with the mod itself.

[Nexus Page](https://www.nexusmods.com/fallout4/mods/109700) · [Authors Guide](Modern%20Weapon%20Behavior%20-%20Authors%20Guide.md)

## Features

For your weapon mods, enabled through JSON files:

* Bullet counted reloads the FO76/Starfield way, with **WPNReload** and **WPNReloadCropped**.
* Tactical reloads without depending on Tactical Reload. Its keywords are also supported.
* Sighted reloads, just like COD and similar games do it.
* Custom animations for starting and stopping a sprint, equipping a weapon while sprinting, entering and leaving ADS, sliding and firing the last round.
* Weapon inspection, ammo check and special attack animations that can be called from Papyrus. The inspection also works with melee weapons.
* Weapon mode switch. A weapon can go through as many modes as its author wants without being drawn again, each one with its own weapon mods and conditions.
* Slide lock. It locks the weapon's bones into a certain position when the magazine is empty.
* Realtime animation replacement based on a set of conditions, similar to Skyrim's Open Animation Replacer.
* Overpenetration, ricochets, hitscan projectiles and a reload that gets faster the emptier the magazine is.

For any animation:

* Annotations to fire any ammo, use any ALCH item, cast a spell or add/remove a single round from the magazine.
* Custom IDLE animations applied to only your left or right arm, without removing your weapon from the screen.
* A Papyrus function to load more rounds (`MWB.LoadRounds`).

For every weapon, enabled/disabled at any time through the [Dear Modding UI](https://github.com/Dear-Modding-FO4/DearModdingUI) menu:

* Tactical sprint and slide.
* Firing your weapon while sprinting.
* Manual reload, bullet in the chamber and drop unspent ammo when reloading.
* Hold to block with melee weapons.
* Hold to fire semi-automatic weapons and fire charged shots automatically on full charge.
* Aim wobble and hold breath for any kind of scope, even iron sights.
* Ammo HUD with more information about your equipped weapon.
* Shorter collision while crouched, so you can get through low obstacles.
* Weapon inertia in first person, which makes your weapon lag behind or move ahead when you look around, move, jump and land.
* Wall proximity in first person, which pulls your weapon back when you get too close to walls and objects.
* Lean to the left and to the right with hotkeys, or automatically while aiming, in first person, third person and Power Armor.
* Hit reactions in first person, which push your weapon away from the direction of the hits you take.
* Options to reduce or disable the movement that the vanilla weapons already do in first person, and the automatic lowering near objects.
* Exclusions that remove features from the weapons or keywords you choose.

MWB also fixes a few vanilla issues, supports See Through Scopes and injects its events and variables into the behaviors during runtime, which makes it compatible with most mods that replace them.

## Supported Runtimes

One DLL for every runtime:

* Old-Gen `1.10.163`
* Next-Gen `1.10.980` and `1.10.984`
* Anniversary Edition `1.11.137` to `1.11.240`

## Pre-requisites

To play:

* [Fallout 4 Script Extender (F4SE)](https://f4se.silverlock.org/)
* [Address Library for F4SE Plugins](https://www.nexusmods.com/fallout4/mods/47327)
* [Dear Modding UI](https://github.com/Dear-Modding-FO4/DearModdingUI)

To build:

* [Visual Studio 2022 or newer](https://visualstudio.microsoft.com/) with the **Desktop development with C++** workload (MSVC and a Windows 10/11 SDK)
* [XMake](https://xmake.io) 3.0.0 or newer
* [Git](https://git-scm.com/)

## Building

```bat
git clone --recurse-submodules https://github.com/LuBuCake/fallout4-modernweaponbehavior
cd fallout4-modernweaponbehavior
xmake f -y -p windows -a x64 -m releasedbg
xmake build
```

The plugin is written to `build/windows/x64/releasedbg/MWB.dll`, with its `MWB.pdb` next to it.

[CommonLibF4](https://github.com/Dear-Modding-FO4/commonlibf4) comes as a git submodule in `lib/commonlibf4`, pinned to the exact commit the release was built with: [`1bd796eb`](https://github.com/Dear-Modding-FO4/commonlibf4/tree/1bd796eb593b32154a0a2bb2e96c3747bae3b0e2). If you cloned without `--recurse-submodules`, run `git submodule update --init --recursive`.

### Visual Studio

```bat
xmake project -k vsxmake
```

Generates a `vsxmake20XX/` solution that stays in sync with `xmake.lua`.

### Installing straight to the game

Set one of these environment variables and run `xmake install`:

* `XSE_FO4_MODS_PATH`: a mod manager's mods folder; the plugin goes to `<path>/MWB/F4SE/Plugins`.
* `XSE_FO4_GAME_PATH`: the game folder; the plugin goes to `<path>/Data/F4SE/Plugins`.

### Troubleshooting

* **`'_Mbstatet': 'struct' type redefinition`**: more than one Windows SDK is installed and the headers got mixed. Pin one: `xmake f -c` and then `xmake f -y -p windows -a x64 -m releasedbg --vs_sdkver=10.0.26100.0`.
* **XMake picks `mingw`**: happens when building from Git Bash. Build from PowerShell or the Developer Command Prompt, or keep `-p windows` in `xmake f`.

## Project Layout

```
src/
  main.cpp     F4SE entry points (OG query and load)
  Actions/     first person only actions and weapon actions allowed per weapon
  Animation/   Animation Replacer
  Arm/         arm-only animations: weapon lock and arm space
  Config/      the per weapon JSON files and the exclusions
  Core/        runtime check, F4SE messages, the equipped weapon and the gun state
  Debug/       trace of animation events and replacer swaps for the debug overlay
  Fire/        MWB_WeaponFireAmmo and MWB_WeaponLeftFireAmmo annotations, charged shots fired on full charge, hold to fire semi-automatic
  HUD/         weapon HUD module and ammo check readout
  Behavior/    MWB's event and variable names added to every behavior loaded
  Hooks/       animation events, attack button, graph manager events, graph notify, clip generators, graph generate, idle start, input, queued events, subgraph animations, animation update
  Magic/       MWB_UseAlchemyItem and MWB_CastSpell annotations
  Melee/       hold to block
  Movement/    the shorter collision while crouching, lean
  Panel/       the Dear Modding UI menu (translatable texts): settings, features, exclusions, changelog, weapon in hand, Animation Replacer, log and debug overlay
  Papyrus/     native functions of the MWB script
  Projectiles/ overpenetration, ricochet and projectiles that hit at once
  Reload/      looped, sighted and tactical reload, sighted bolt charge, bullet in the chamber, drop unspent ammo, manual reload, bolt charge resync, quick reload, extra rounds
  Settings/    MWB.ini and MWB_Custom.ini (with a one time import of the old MCM settings)
  Sprint/      sprint transitions, third person sprint camera, firing while sprinting, tactical sprint and slide
  Viewmodel/   the first person weapon inertia, wall proximity and hit reactions
  Weapon/      the draw cut by actions, weapon mode switch and pose, slide lock, weapon bones, scope sway, aim down sight, sighted fire jiggle, full equip, last shot clips, lowering and raising the weapon, aiming right after a save loads, the weapon graph's sights (See Through Scopes), events sent to the weapon's own behavior and the weapon's zoom matching the world's
```

## Credits

* Wushen, whose [fork](https://github.com/wushen233/fallout4-modernweaponbehavior) came up with the idea of swapping weapon mods in the player's hands without drawing the weapon again and keeping the rounds in the magazine.

## License

Modern Weapon Behavior codebase is licensed under [GPL-3.0](LICENSE) WITH the [Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)](EXCEPTIONS), the same terms as CommonLibF4.
Please refer to the LICENSE and EXCEPTIONS files for detailed information.
