Modern Weapon Behavior
======================

F4SE plugin of **Modern Weapon Behavior (MWB)**, an all-in-one overhaul of Fallout 4's weapon behaviors for first and third person.

This repository holds the source code of the plugin (`MWB.dll`) as released on Nexus Mods. The behavior files, animations, scripts and interface files ship with the mod itself.

Weapon authors: the [Authors Guide](Modern%20Weapon%20Behavior%20-%20Authors%20Guide.md) explains the per weapon JSON, the clips and the animation annotations (the same guide ships with the mod, next to the ESP).

## Features

* Looped reload the way Bethesda does it in Fallout 76 and Starfield: one shell per pass, blended passes, cancel at the end of the pass with the fire or reload button (the end of the clip always plays), and the aim kept from cutting the reload short. Driven by the `MWB_Reload` annotation (`InsertShell` adds one round and `RemoveShell` takes one out, on any weapon; `CallLoop` calls the next pass), for NPCs too.
* Tactical reload, sighted reload, sprint transitions and sprinting equips, chosen per weapon through JSON files, by weapon, keyword or form list. Weapons whose own behavior plays a tactical reload on Tactical Reload's events keep it.
* Inspect (guns and melee weapons), ammo check (with an on-screen magazine readout, optionally on every gun), special attack and fire mode switch (optionally an instant switch on every gun, experimental), callable from Papyrus and Dear Modding UI hotkeys.
* Arm-only animations, one per arm at a time (a new one restarts the arm unless either is locked), with weapon lock (guns and melee weapons), slide lock (with lock and release sounds, nodes hidden while locked, and an option to wait for the last shot clip) and per fire mode weapon bone poses.
* Animation annotations to fire ammo (with no recoil, from the weapon or from the `WeaponLeft` bone with `MWB_WeaponLeftFireAmmo`), use items and cast spells from any animation.
* Animation Replacer: weapon mods swap any of their clips for others, in order or at random, by conditions such as magazine and reserve ammo, ammo type, fire mode, aiming, sprinting, tactical sprinting, sliding, sneaking, movement direction, perks, magic effects, actor values, graph variables or the conditions of a Creation Kit form. Rules without a weapon apply to every weapon and to none, for the animations they all share.
* Weapon HUD module (with the names given at the workbench, and an option to keep it from fading out), bullet in the chamber, drop unspent ammo on reload and manual reload, where only the reload button reloads and the trigger on an empty magazine dry fires (the last three with per weapon exclusions).
* Hold to block for melee and fists, and firing while sprinting in first person.
* A hotkey to lower and raise the weapon in first person, using the game's own gun down idles.
* Charged shots fired on full charge, like a fusion rifle: weapons that charge fire by themselves once fully charged, and letting go earlier cancels the charge.
* Hold to fire semi-automatic: holding the trigger keeps a semi-automatic gun firing, after a short delay so an ordinary click still fires once.
* Tactical sprint (first and third person) and slide (first person), as in Call of Duty, with optional clips per weapon and a slide sound per floor material; pressing sprint during a tactical sprint goes back to the regular sprint, and jumping while sprinting plays the sprint stop and start clips. The slide follows the slope of the ground (faster downhill, ending uphill) and steers with the movement keys, and an option leaves action points to the tactical sprint alone.
* Last shot clips: a fire animation of its own for the last round in the magazine, from the hip and from the sights.
* Shots, per weapon or per workbench part through the JSON files: overpenetration (going through several targets), ricochet off walls, projectiles that stick where they land and hit at once, and a reload that gets faster the emptier the magazine is.
* Papyrus functions to put more rounds in the magazine (`MWB.LoadRounds`) and to send an animation event to the weapon's own behavior (`MWB.NotifyWeaponGraph`).
* Bolt charge while aiming that stays in the sights, always follows the shot and carries on through a sprint; in third person the bolt waits for the shot as well.
* See Through Scopes' 3D scopes follow the real aim, so they no longer blink at the start of a sighted bolt charge or reload.
* Aim sway and hold breath, the game's own, for regular scopes, 3D scopes and sights without a scope, each with its own setting; an option fades the sway out while holding breath, so the sights glide back to the center. 3D scopes stay still in the sights after every shot.
* With a weapon field of view different from the world's, aiming with a zoom magnifies the weapon and the scope as much as the world.
* An option (off by default) makes the player's collision shorter while crouching, to get under low obstacles, and keeps the player crouched until there is room above; invisible trigger areas don't count as a ceiling.
* Aim down sight in and out animations timed to the weapon's sight speed, and a setting for the sighted fire jiggle.
* Animation clips missing from the AnimTextData still load.
* MWB's animation events and variables are added in memory to every character behavior the game loads, so the mod ships only the behaviors it changes and works under other mods' root behaviors, including ones with stray variable values (such as Tactical Reload's Power Armor root).
* A setting to play the full equip animation instead of the quick one when switching weapons from favorites, guns and melee weapons.
* In first person, firing, aiming, bashing, throwing a grenade, reloading or a weapon action cuts the draw animation short; jumping and sprinting carry on over it. Stopping the sprint cuts a weapon's own sprinting draw animation, straight into its sprint stop clip.
* A menu in [Dear Modding UI](https://github.com/Dear-Modding-FO4/DearModdingUI): settings saved as they are edited, hotkeys, a feature list, the changelog and an exclusions editor, where players take any feature away from the weapon in hand, or from every weapon with one of its keywords, at once. For weapon authors: the weapon in hand, the Animation Replacer's rules, a live log and an on-screen debug overlay. Every text of the menu can be translated (`Interface/Translations`).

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
  Movement/    the shorter collision while crouching
  Panel/       the Dear Modding UI menu (translatable texts): settings, features, exclusions, changelog, weapon in hand, Animation Replacer, log and debug overlay
  Papyrus/     native functions of the MWB script
  Projectiles/ overpenetration, ricochet and projectiles that hit at once
  Reload/      looped, sighted and tactical reload, sighted bolt charge, bullet in the chamber, drop unspent ammo, manual reload, bolt charge resync, quick reload, extra rounds
  Settings/    MWB.ini and MWB_Custom.ini (with a one time import of the old MCM settings)
  Sprint/      sprint transitions, third person sprint camera, firing while sprinting, tactical sprint and slide
  Weapon/      the draw cut by actions, fire mode switch and pose, slide lock, weapon bones, scope sway, aim down sight, sighted fire jiggle, full equip, last shot clips, lowering and raising the weapon, aiming right after a save loads, the weapon graph's sights (See Through Scopes), events sent to the weapon's own behavior and the weapon's zoom matching the world's
```

## License

Modern Weapon Behavior codebase is licensed under [GPL-3.0](LICENSE) WITH the [Modding Exception AND GPL-3.0 Linking Exception (with Corresponding Source)](EXCEPTIONS), the same terms as CommonLibF4.
Please refer to the LICENSE and EXCEPTIONS files for detailed information.
