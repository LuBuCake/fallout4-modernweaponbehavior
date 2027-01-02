# Modern Weapon Behavior: guide for weapon authors

Welcome to the guide for Modern Weapon Behavior (MWB)! Here you'll find everything you need to bring its features to your
weapon mods: bullet counted reloads, sprint and ADS transitions, sighted and tactical reloads, inspection and ammo check
animations, slide lock, weapon mode switch and more.

Most features are enabled per weapon with a small `.json` file that ships with your mod. The others are animation
annotations or IDLE records that work with any animation. Your players never have to edit anything.

MWB also has features that work with every weapon on their own. This guide only covers the ones that may need something
from you.

## Contents

- [Quick start](#quick-start)
- [Before you start](#before-you-start)
- [The JSON file](#the-json-file)
- [Exclusions](#exclusions)
- **Weapon features (JSON)**
  - [Looped reload](#looped-reload)
  - [Sprint transitions](#sprint-transitions)
  - [Tactical sprint and slide](#tactical-sprint-and-slide)
  - [Sighted reload](#sighted-reload)
  - [Aim in and aim out](#aim-in-and-aim-out)
  - [Last shot](#last-shot)
  - [Tactical reload](#tactical-reload)
  - [Inspect, ammo check and special attack](#inspect-ammo-check-and-special-attack)
    - [Ammo check display](#ammo-check-display)
  - [Slide lock](#slide-lock)
  - [Weapon mode switch](#weapon-mode-switch)
  - [Block reload](#block-reload)
  - [Shots: overpenetration, ricochet and instant hit](#shots-overpenetration-ricochet-and-instant-hit)
  - [Quick reload](#quick-reload)
  - [Weapon inertia](#weapon-inertia)
  - [Wall proximity](#wall-proximity)
  - [Hit reaction](#hit-reaction)
  - [Animation replacer](#animation-replacer)
- **Every gun (no JSON)**
  - [Bullet in the chamber](#bullet-in-the-chamber)
  - [3D scopes](#3d-scopes)
  - [Bolt action timing](#bolt-action-timing)
- **Animation features (no JSON)**
  - [Arm animations](#arm-animations)
  - [Fire another ammo: `MWB_WeaponFireAmmo`](#fire-another-ammo-mwb_weaponfireammo)
  - [Use an item: `MWB_UseAlchemyItem`](#use-an-item-mwb_usealchemyitem)
  - [Cast a spell: `MWB_CastSpell`](#cast-a-spell-mwb_castspell)
  - [Your own annotations: `MWB_Event`](#your-own-annotations-mwb_event)
- **Scripts**
  - [More rounds in the magazine: `MWB.LoadRounds`](#more-rounds-in-the-magazine-mwbloadrounds)
  - [Events by conditions: `weaponGraphEvents`](#events-by-conditions-weapongraphevents)
- **Reference**
  - [Animations](#animations)
  - [Annotations](#annotations)
  - [Player settings](#player-settings)
  - [Troubleshooting](#troubleshooting)

---

## Quick start

1. **Create the animations** for the features you want (`WPNReloadCropped.hkx` for a looped reload, for example) and put
   them in your weapon's animation folder, next to the other ones. See [Animations](#animations).
2. **Create a `.json` file** named after your mod (`MyWeapons.json`, for example) that lists your weapon and enables its
   features:

   ```json
   {
       "entries": [
           { "plugin": "MyWeapons.esp", "keyword": "AnimsMyShotgun", "loopedReload": true, "inspect": true }
       ]
   }
   ```

3. **Ship it** in `Data\F4SE\Plugins\MWB\`.
4. **Generate your weapon's AnimTextData** with MWB installed. This is recommended but not required (see
   [Before you start](#before-you-start)).
5. **Test it.** `MWB.log` lists every entry it has read and any problem found in them (see
   [Troubleshooting](#troubleshooting)).

---

## Before you start

**Your weapon must use the vanilla gun behavior.** MWB's features live in its own version of `GunBehavior.hkx` (1st
person) and `WeaponBehavior.hkx` (3rd person). Nearly every gun already uses them, so there is nothing to do. If your
weapon has a custom behavior file instead, it will not have access to most of them.

**AnimTextData is recommended, not required.** MWB loads any animation from this guide even when it's missing from your
weapon's AnimTextData (`Meshes\AnimTextData\`), so a new animation works as soon as you drop it in the weapon's animation
folder. You should still generate it, since that's how the game expects weapon animations to ship. Do it again whenever
you add one of the animations from this guide, **with MWB installed and active** so the Creation Kit can see its behaviors:

1. **Delete your mod's current `Meshes\AnimTextData` folder**, because the Creation Kit doesn't regenerate what already
   exists for the plugin.
2. Generate it again from the command line:

   ```
   CreationKit.exe -GenerateAnimInfo:"MyWeapons.esp" <Data folder> <output folder> --speed --stance
   ```

3. Ship the new `Meshes\AnimTextData` folder from the output folder with your mod.

**OBS**: Don't use `--forceAll` instead of deleting the folder. It also regenerates the AnimTextData of every master
plugin, which means thousands of files that your mod shouldn't ship.

**Let your players know.** List MWB as a requirement (or as an optional one) on your mod page, and tell them that its
behavior files must win over any other mod that replaces the same files.

---

## The JSON file

Every file has a list called `"entries"`. Each entry points to a weapon, to a keyword shared by several weapons or to a form
list with weapons and keywords, and enables the features that it uses:

```json
{
    "entries": [
        {
            "plugin": "MyWeapons.esp",
            "keyword": "AnimsMyRifle",
            "loopedReload": { "delay": 0.25 },
            "sprintTransitions": { "equip": true },
            "sightedReload": true,
            "tacticalReload": { "thirdPerson": true },
            "inspect": { "empty": true },
            "ammoCheck": true,
            "specialAttack": true,
            "slideLock": { "bones": [ { "name": "WeaponBolt", "y": -10 } ] },
            "aimDownSight": true
        },
        {
            "plugin": "MyWeapons.esp",
            "weapon": "0x000801",
            "loopedReload": true
        },
        {
            "plugin": "MyWeapons.esp",
            "formList": "0x000810",
            "sightedReload": true
        }
    ]
}
```

### Entry keys

Each entry has **one** of `keyword`, `weapon` or `formList`, and at least one feature. The one exception is a
[global animation entry](#global-rules), which has none of the three and only `animationReplacements`.

| Key | Required | Description |
|---|---|---|
| `plugin` | With a FormID | The entry only counts if this plugin is loaded, so one file can cover several optional mods. |
| `keyword` | One of the three | A keyword, by editor ID (`"AnimsLeverAction"`) or by FormID (`"0x000805"`). |
| `weapon` | One of the three | A weapon, by FormID only (`"0x000801"`). |
| `formList` | One of the three | A form list (FLST), by FormID only (`"0x000810"`). See [Form lists](#form-lists). |
| `loopedReload` | No | [Looped reload](#looped-reload) |
| `sprintTransitions` | No | [Sprint transitions](#sprint-transitions) |
| `sightedReload` | No | [Sighted reload](#sighted-reload) |
| `tacticalReload` | No | [Tactical reload](#tactical-reload) |
| `inspect`, `ammoCheck`, `specialAttack` | No | [Inspect, ammo check and special attack](#inspect-ammo-check-and-special-attack) |
| `slideLock` | No | [Slide lock](#slide-lock) |
| `weaponModeSwitch` | No | [Weapon mode switch](#weapon-mode-switch) |
| `blockReload` | No | [Block reload](#block-reload) |
| `weaponGraphEvents` | No | [Events by conditions](#events-by-conditions-weapongraphevents) |
| `aimDownSight` | No | [Aim in and aim out](#aim-in-and-aim-out) |
| `slide` | No | [Tactical sprint and slide](#tactical-sprint-and-slide) |
| `fireLast` | No | [Last shot](#last-shot) |
| `overpenetration`, `ricochet`, `instantHit` | No | [Shots](#shots-overpenetration-ricochet-and-instant-hit) |
| `quickReload` | No | [Quick reload](#quick-reload) |
| `viewmodelInertia` | No | [Weapon inertia](#weapon-inertia) |
| `wallProximity` | No | [Wall proximity](#wall-proximity) |
| `hitReaction` | No | [Hit reaction](#hit-reaction) |
| `animationReplacements` | No | [Animation replacer](#animation-replacer) (a list of rules, not `true`/`false`) |

**Enabling a feature:** `true` enables it with the default options. An object (`{ "delay": 0.25 }`) enables it and changes
only the options that you list, so `{}` is the same as `true`. Use `false`, or just leave the key out, to keep it disabled.

### Rules

- **FormIDs** start with `0x`. They work with or without the load order prefix, and with light (ESL) plugins.
- **Comments** `//` and `/* */` are allowed.
- **Errors are reported in `MWB.log`.**
  - A file that is not valid JSON, or has an unknown key (a typo such as `"dealy"`), is skipped whole. The log gives
    the line and column.
  - An entry with a bad value (a keyword or weapon that doesn't exist) is skipped alone.
  - A bad option (a negative delay, a slide lock without bones) skips only that feature.
- **Several entries for the same weapon:** the most specific one wins, in this order:
  1. an entry naming the weapon;
  2. a form list with the weapon in it;
  3. an entry with one of its keywords;
  4. a form list with one of its keywords.

  Between two entries of the same kind the first one read wins, and files are read in alphabetical order. This lets you cover
  a family of weapons with one keyword entry and change a single one of them with a weapon entry. The tactical reload is the
  only exception (see its section).
- **Name your file after your mod**, so it never replaces another mod's file.

### Form lists

A `formList` entry enables its features for every weapon in the list and for every weapon that has one of the keywords in the
list, so you can keep a whole family of weapons in one FLST instead of writing one entry for each.

- Only weapons (WEAP) and keywords (KYWD) count. Anything else in the list is ignored, and a form list inside the list
  is not opened.
- The list is read whenever MWB checks a weapon (when it's equipped) and not only at startup. This means that forms added by
  your scripts with `FormList.AddForm` also count, starting from the next time the weapon is equipped.
- `MWB.log` says, at startup, how many weapons and keywords the list holds and how many other items it ignores.
- Exclusions take `formList` too.

---

## Exclusions

An exclusion removes features from a weapon, no matter what enabled them: another mod's `.json`, a keyword entry or a feature
that works with every gun (like [Bullet in the chamber](#bullet-in-the-chamber)). Exclusions have their own folder,
`Data\F4SE\Plugins\MWB\Exclusions\`, with one file per mod:

```json
{
    "entries": [
        { "plugin": "MyWeapons.esp", "weapon": "0x000801", "exclude": [ "bulletInChamber" ] },
        { "plugin": "MyWeapons.esp", "keyword": "AnimsMyRevolver", "exclude": [ "bulletInChamber", "slideLock" ] }
    ]
}
```

- Each entry names the weapon, keyword or form list the same way as in [The JSON file](#the-json-file) (`plugin`,
  and `keyword`, `weapon` or `formList`), and lists in `exclude` the features it never gets.
- `exclude` takes the feature keys of the JSON file (`loopedReload`, `sprintTransitions`, `sightedReload`,
  `tacticalReload`, `inspect`, `ammoCheck`, `specialAttack`, `slideLock`, `weaponModeSwitch`, `blockReload`, `weaponGraphEvents`, `aimDownSight`, `slide`, `fireLast`,
  `overpenetration`, `ricochet`, `instantHit`, `quickReload`, `viewmodelInertia`, `wallProximity`,
  `hitReaction`),
  `bulletInChamber`, `dropUnspentAmmo` (the player option that drops the rounds left in the magazine on the ground when
  reloading) and `manualReload` (the player option that stops the automatic reload on an empty magazine: an excluded
  weapon still reloads on its own).
- An exclusion always wins, whatever the order of the files. An unknown name in `exclude` is reported in the log and ignored, but the rest of the entry still counts.
- MWB ships `Exclusions\Fallout4.json` (the installer's recommended *Default exclusions* option),
  which takes the round in the chamber away from the vanilla and DLC revolvers, the Double-Barrel Shotgun and the
  weapons without a chamber (Flamer, Minigun, Broadsider, Cryolator, Junk Jet, Thirst Zapper). **Revolvers from your mod need an exclusion of
  their own**: the game cannot tell a revolver apart.

---

## Looped reload

*First and third person.* MWB brings the FO76/Starfield way of doing bullet counted reloads. The weapon inserts one shell per
loop and keeps looping until the magazine is full.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyShotgun", "loopedReload": true }
```

| Option | Default | Description |
|---|---|---|
| `delay` | `0` | Extra seconds to wait before the next loop. You usually don't need it. Keep it short, since it must end before the `reloadEnd` of `WPNReloadCropped`. |

**How the animations work**

- `WPNReload` plays the start of the reload and the first loop. `WPNReloadCropped` plays every loop after that. Both of them end
  the reload when the magazine is full.
- These annotations control the loop, in both `WPNReload` and `WPNReloadCropped`:

  | Annotation | What it does |
  |---|---|
  | `MWB_Reload.InsertShell` | Loads one shell. An animation can have more than one (a first shell through the ejection port, or a loop that loads two or four). Works in any weapon's reload, looped or not. |
  | `MWB_Reload.CallLoop` | Starts the next loop (`WPNReloadCropped`) here, if the magazine still needs more than the rest of this animation loads. Put it after the last `InsertShell`, where the next loop should blend in. It is ignored if `loopedReload` is off. |
  | `MWB_Reload.RemoveShell` | Takes one round out of the magazine and sends it back to the reserve, the opposite of `InsertShell`. It does nothing when the magazine is empty. Use it for a round pulled from the chamber before the reload, for example. Works in any animation, looped or not, and a later `InsertShell` can load the round back. |

- **Don't use `reloadComplete` in these animations**, because it's the vanilla annotation that fills the whole magazine at once.
- One loop can have several `InsertShell`. If the magazine gets full in the middle of it, the animation jumps to its last
  `InsertShell` and plays the ending from there. For example, a loop that inserts four shells when only two are missing plays the
  first two, then the moment of the last one and the ending. Make the animation look the same at every `InsertShell` (with the
  hand at the loading port) so your players don't notice the jump.
- NPCs follow the same annotations as the player.
- **Without the loop:** `InsertShell` also works in the `WPNReload` of weapons that don't have `loopedReload` (or have it
  excluded). For example, a revolver with six `InsertShell`, one per chamber, only loads the missing rounds and jumps to the last
  one in the same way. This animation can't have `reloadComplete` either. If it has fewer `InsertShell` than there are missing
  rounds, the magazine will not be filled completely.
- Pressing fire or reload stops the reload at the end of the current loop. Aiming can only interrupt the last loop.

**The weapon needs**

- `WPNReloadCropped.hkx` next to `WPNReload.hkx`, in the first person animation folder and in the third person one.
- With a [tactical reload](#tactical-reload): `WPNReloadReserveCropped.hkx` too.

> **Updating from MWB 2.3 or older:** `reloadComplete` used to load one shell at a time. Rename every `reloadComplete` in your
> looped animations to `MWB_Reload.InsertShell`, then add `MWB_Reload.CallLoop` right after the last one in each animation (the
> same time is fine). If you don't, the weapon fills its magazine at once and never loops.

> **OBS**: The installer has an optional *Lever Action fix*, which adds the loop to the Lever Action Rifle from Far Harbor. Its
> `DLCCoast.json` is a working example that you can look at.

---

## Sprint transitions

*First person.* MWB lets you create custom animations for starting and stopping a sprint:

```
idle or run -> WPNSprintStart -> WPNSprint -> WPNSprintStop -> idle or run
```

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "sprintTransitions": true },
{ "plugin": "MyWeapons.esp", "weapon": "0x000802", "sprintTransitions": { "stop": false, "equip": true } }
```

| Option | Default | Description |
|---|---|---|
| `start` | `true` | Play `WPNSprintStart`. |
| `stop` | `true` | Play `WPNSprintStop`. |
| `equip` | **`false`** | Drawing the weapon while sprinting plays `WPNEquipSprinting` (or `WPNEquipFastSprinting`) instead of `WPNEquip` (`WPNEquipFast`), then goes straight into `WPNSprint`. If the sprint stops midway, the animation is cut and `WPNSprintStop` plays (when `stop` is on), or the weapon goes back to the idle or run. |

**How the animations work**

- You don't need any annotations. Each animation blends in over 0.1 s, and blends into the next one over its last 0.1 s.
- You don't need footstep sounds either. MWB plays the sprinting footsteps during `WPNSprintStart`, and the walking ones during
  `WPNSprintStop` if the player keeps walking.
- `WPNSprintStart` should end in the pose `WPNSprint` starts in. It can ramp the sprint field of view up (the Z
  translation of the `Camera Control` bone).
- `WPNSprintStop` should start in the sprint pose and end in the idle pose, with the field of view back to normal.
  Firing, aiming and reloading cut it short.
- `WPNEquipSprinting` / `WPNEquipFastSprinting` work like `WPNEquip`: the weapon is ready 0.5 s before the animation ends.
- **Jumping while sprinting** also uses them. `WPNSprintStop` plays while the player is in the air and `WPNSprintStart` plays when
  landing, each one only if it is enabled.

**The weapon needs**

- `WPNSprintStart.hkx` and/or `WPNSprintStop.hkx` next to `WPNSprint.hkx` (and the equip animations, with `equip`).

---

## Tactical sprint and slide

*Tactical sprint: first and third person. Slide: first person.* MWB has a tactical sprint and a slide, just like in Call of Duty.
Pressing the sprint key again while sprinting starts the faster **tactical sprint**, and pressing it once more goes back to the
normal one. Crouching while sprinting makes the player **slide**.

Both are player options, OFF by default (page *Movement* of the Dear Modding UI menu, sections *Tactical Sprint* and *Slide*), and
they work with every weapon without any extra animation. The tactical sprint isn't interrupted by jumping. In third person it plays
the normal sprint faster, and in first person you can create animations for it:

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle",
  "sprintTransitions": { "tacticalStart": true, "tactical": true, "tacticalStop": true },
  "slide": { "start": true, "loop": true, "end": true } }
```

```
sprint -> WPNSprintTacticalStart -> WPNSprintTactical -> WPNSprintTacticalStop -> idle or run
sprint -> WPNSlide -> WPNSlideLoop -> WPNSlideEnd -> idle
```

| Key | Default | Description |
|---|---|---|
| `tacticalStart` (in `sprintTransitions`) | `false` | Play `WPNSprintTacticalStart` when the tactical sprint begins, and again when the sprint comes back during it (after firing with *Fire while sprinting*, for instance). |
| `tactical` (in `sprintTransitions`) | `false` | Play `WPNSprintTactical` as the tactical sprint's loop. Without it the tactical sprint loops `WPNSprint`, played faster. |
| `tacticalStop` (in `sprintTransitions`) | `false` | Play `WPNSprintTacticalStop` when the tactical sprint stops. Without it, `WPNSprintStop` (if `stop` is on). |
| `slide` | `false` | The slide animations. `true` plays only `WPNSlide`, or use an object with the keys below. |
| `start` (in `slide`) | `true` | Play `WPNSlide` when the slide begins. Without `start` and `loop`, the slide begins with the weapon's sprint stop animation (`WPNSprintTacticalStop` or `WPNSprintStop`), if it has one. |
| `loop` (in `slide`) | `false` | Play `WPNSlideLoop` until the slide ends, after `WPNSlide` or from the beginning if `start` is off. |
| `end` (in `slide`) | `false` | Play `WPNSlideEnd` when the slide ends. |

**How the animations work**

- You don't need any annotations. Each animation blends in over 0.1 s, and blends into the next one over its last 0.1 s.
- `WPNSprintTactical` and `WPNSlideLoop` loop and the others play once. The three tactical animations play at the sprint's speed.
- MWB also plays the footsteps here: the tactical sprint's during `WPNSprintTacticalStart` and the walking ones during
  `WPNSprintTacticalStop`.
- `WPNSprintTacticalStart` should start in the sprint pose and end in the pose that `WPNSprintTactical` starts in. It can also
  play straight from the idle or run when the sprint comes back as a tactical one.
- `WPNSprintTacticalStop` should end in the idle pose with the field of view back to normal, like `WPNSprintStop`.
- Jumping during the tactical sprint plays `WPNSprintTacticalStop` (or `WPNSprintStop`) while in the air and, on
  landing, `WPNSprintTacticalStart` (or straight into `WPNSprintTactical`), as with the
  [sprint transitions](#sprint-transitions).
- `WPNSlide` starts in the sprint pose. It ends in the pose that `WPNSlideLoop` or `WPNSlideEnd` starts in, or in the idle pose if you use neither.
  It always plays until its end when the slide isn't interrupted. If the slide ends first, the loop is skipped.
- `WPNSlideLoop` loops until the slide ends, which can take a while when sliding downhill. The slide lasts 0.75 s by default and your
  players can set it from 0.1 to 2 s, so keep `WPNSlide` short if you want the loop to be seen.
- `WPNSlideEnd` plays once and ends in the idle pose. It can start at any point of the loop, so avoid big movements in the loop.
  Without `WPNSlideLoop` it plays right after `WPNSlide`.
- Standing up during the slide goes straight to `WPNSlideEnd`, or to the idle if you don't have it. Firing, aiming and reloading
  interrupt all three animations, and they are allowed after the first 0.05 s. The loop comes back after a shot if the player is still sliding.

**The weapon needs**

- `WPNSprintTacticalStart.hkx`, `WPNSprintTactical.hkx`, `WPNSprintTacticalStop.hkx`, `WPNSlide.hkx`,
  `WPNSlideLoop.hkx` and/or `WPNSlideEnd.hkx`, next to
  `WPNSprint.hkx`, for the keys you turn on.

---

## Sighted reload

*First person.* MWB lets your players aim while reloading, just like COD and similar games do. It works like `WPNBoltChargeReady`
and `WPNBoltChargeSighted`: one animation blends into the other, at the same point, whenever the player starts or stops aiming. The
view zooms in as usual and a looped reload keeps looping. Firing has to wait for the reload to end, and a reload that ends while
aiming ends in the aimed pose.

It has no options, so just enable it with `true`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "sightedReload": true }
```

**The weapon needs** these animations, next to `WPNReload.hkx`:

| Animation | Sighted version of | Needed |
|---|---|---|
| `WPNReloadSighted.hkx` | `WPNReload` | Always |
| `WPNReloadSightedCropped.hkx` | `WPNReloadCropped` | With a looped reload |
| `WPNReloadReserveSighted.hkx` | `WPNReloadReserve` | With a tactical reload |
| `WPNReloadReserveSightedCropped.hkx` | `WPNReloadReserveCropped` | With both |

- Each sighted animation must be **as long as** the animation it mirrors and have the **same annotations at the same times**
  (`reloadComplete`, sounds...).
- End each sighted animation in the pose of `WPNIdleSighted`. A reload that ends while aiming cuts straight to the sighted idle,
  without any blending, so the next shot can play in full.
- If a matching sighted animation is missing, aiming during that reload shows a broken pose.

---

## Aim in and aim out

*First person.* MWB lets you create two animations for your ADS (aim down sights) transitions, `WPNAimDownSightIn` and
`WPNAimDownSightOut`. They replace the vanilla blend between the hip pose and the sighted pose:

```
idle or walk -> WPNAimDownSightIn -> sighted idle ... -> WPNAimDownSightOut -> idle or walk
```

It has no options, so just enable it with `true`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "aimDownSight": true }
```

**How the animations work**

- **Create both animations.** `aimDownSight` always uses the two of them, so if one is missing from the weapon's animation folder,
  that transition snaps to a broken pose.
- **Their playback speed matches the weapon.** Each animation is sped up or slowed down to last exactly as long as the weapon's
  sighted transition (`fSightedTransitionSeconds`, including its mods), which is also the time that the view takes to zoom in. For
  example, a 15-frame animation (0.5 s) plays twice as fast on a weapon with a 0.25 s transition. This means that you can create
  the animations with whatever duration you feel like.
- `WPNAimDownSightIn` should start in the hip idle pose and end in the sighted idle pose. `WPNAimDownSightOut` does the opposite.
- You don't need any annotations. Each animation blends in over 0.1 s, and blends into the next pose over 0.1 s at its end.
- Firing during `WPNAimDownSightIn` already fires from the sights, like in the vanilla transition. `WPNAimDownSightOut` is
  interrupted by aiming again, reloading, throwing a grenade or bashing.
- The vanilla blend is still used when aiming in or out during automatic fire, a bolt charge or a charge-up. Aiming during a
  [sighted reload](#sighted-reload) switches the reload animation as usual.

**The weapon needs** `WPNAimDownSightIn.hkx` and `WPNAimDownSightOut.hkx`, next to its other first person animations.

---

## Last shot

*First person. Third person is optional. Single shot only.* MWB lets you create a different firing animation for the last round in
the magazine: `WPNFireLastReady` from the hip, `WPNFireLastSighted` from the sights and `WPNFireLastReadySlave` in third person.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyPistol", "fireLast": true },
{ "plugin": "MyWeapons.esp", "weapon": "0x000804", "fireLast": { "sighted": false } }
```

| Option | Default | Description |
|---|---|---|
| `ready` | `true` | Play `WPNFireLastReady` for the last shot from the hip. Off: the usual `WPNFireSingleReady`. |
| `sighted` | `true` | Play `WPNFireLastSighted` for the last shot from the sights. Off: the usual `WPNFireSingleSighted`. |
| `firstPerson` | `true` | Play the first person animations (`ready`, `sighted`). |
| `thirdPerson` | `false` | Play `WPNFireLastReadySlave` for the last shot in third person, from the hip and from the sights. |

**How the animations work**

- Each animation replaces the usual firing one and works the same way, so give it the same annotations as your
  `WPNFireSingleReady` / `WPNFireSingleSighted` (sounds and everything else). The player can fire again from 0.5 s before its end,
  and it blends into the idle 0.33 s before its end (0.4 s from the sights).
- This is a good place to show the slide or bolt locking back. The [slide lock](#slide-lock) kicks in during the animation, or
  after it if you use `disableInFireLast`.
- **Third person:** the weapon's own fire animation is `WPNFireSingleReadySlave`, the same from the hip and from the
  sights (the body's firing animations are shared by every weapon of the grip). `WPNFireLastReadySlave` takes its place on the
  last shot: make it like your `WPNFireSingleReadySlave`.
- Automatic fire keeps its usual animations, also for the last round.
- **Turn on only the animations the weapon has.** An animation that is on but missing from the weapon's animation folder shows a
  broken pose on the last shot.

**The weapon needs** `WPNFireLastReady.hkx` and/or `WPNFireLastSighted.hkx`, next to `WPNFireSingleReady.hkx`. With `thirdPerson`, it also needs `WPNFireLastReadySlave.hkx` next to each `WPNFireSingleReadySlave.hkx` of the weapon (the `Player`
folder too, if it has one).

---

## Tactical reload

*First person. Third person is optional.* The weapon plays `WPNReloadReserve` instead of `WPNReload` when there are still rounds in
the magazine.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "tacticalReload": true },
{ "plugin": "MyWeapons.esp", "weapon": "0x000804", "tacticalReload": { "thirdPerson": true } }
```

| Option | Default | Description |
|---|---|---|
| `firstPerson` | `true` | Use it in first person. |
| `thirdPerson` | `false` | Use it in third person. Turn it on only if the weapon has a third person `WPNReloadReserve` too. |

**OBS**: Unlike the other features, **every** keyword entry that matches a weapon counts here. If any of them enables first or third
person, it is enabled. An entry naming the weapon itself still wins over all of them.

**Weapons made for the Tactical Reload mod work without any changes.** MWB has its own implementation of the tactical reload and
ships with a `TacticalReload.json` that enables it for that mod's keywords (`AnimsReloadReserve` in first person and
`AnimsReloadReserve3rd` in third person). The extra animations from Tactical Reload (jammed reload, fire mode switch, dry fire, last
round and empty equip) don't play. Those actions use the weapon's normal animations.

**The weapon needs**

- `WPNReloadReserve.hkx` next to `WPNReload.hkx` (also in the third person folder, with `thirdPerson`).
- With a looped reload: `WPNReloadReserveCropped.hkx`. With a sighted reload: the Reserve sighted animations (see
  [Sighted reload](#sighted-reload)).

> **OBS**: This has not been tested yet with big guns and shoulder-mounted weapons.

---

## Inspect, ammo check and special attack

*First person.* MWB adds 3 new animations for you to play with: `WPNInspect`, `WPNAmmoCheck` and `WPNSpecialAttack`. Your mod can
call them from anywhere (a hotkey, a holotape, a menu button, a quest script...) with the `MWB` Papyrus script, `Scripts\MWB.pex`. To
compile your own scripts with it, add `Scripts\Source\User\MWB.psc` to your compiler's import path.

| Function | Plays | JSON key |
|---|---|---|
| `MWB.Inspect()` | `WPNInspect` | `inspect` |
| `MWB.AmmoCheck()` | `WPNAmmoCheck` | `ammoCheck` |
| `MWB.SpecialAttack()` | `WPNSpecialAttack` | `specialAttack` |

Each function only works with weapons that have its key enabled. It returns `True` if the animation started, or `False` if it can't
start right now or if the equipped weapon doesn't have an entry for it.

**First person only.** In third person all of them are refused and return `False`, and the camera doesn't change. Your script must be
ready for that, by doing nothing or by telling the player, for example.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "inspect": true, "specialAttack": true }
```

```papyrus
If MWB.Inspect()
    ; the inspect animation is playing
EndIf
```

**Options for `inspect` and `ammoCheck`**

| Option | For | Default | Description |
|---|---|---|---|
| `empty` | both | `false` | With an empty magazine, play `WPNInspectEmpty` / `WPNAmmoCheckEmpty` instead: the slide locked back, the bolt open, an empty magazine... With a round in the magazine, the normal animation plays. |
| `bone` | `ammoCheck` | `"WeaponMagazine"` | Where the [ammo check display](#ammo-check-display) points: a bone of the first person skeleton or any node of the weapon's model. |

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "inspect": { "empty": true }, "ammoCheck": { "empty": true, "bone": "WeaponBolt" } }
```

**Hotkeys:** your players can set the keys for *Inspect weapon* and *Check ammo* in the hotkey manager of Dear Modding UI. They work
with every weapon that has `inspect` / `ammoCheck` in its entry, so you don't need to create your own. The special attack doesn't have
a hotkey, so you must implement its activation in your mod.

**Inspect and ammo check**

- Start only from the hip idle: weapon out, not aiming, nothing else going on.
- Anything the player does (fire, reload, aim, melee, sprint) cuts them short.
- Footsteps keep playing while walking, and the weapon blends back to the idle when the animation ends.

**Melee weapons** can also be inspected, with the same `inspect` key, hotkey and `MWB.Inspect()`. Their `WPNInspect.hkx` plays from the
melee idle and is interrupted by attacking, blocking, jumping and sprinting. They don't support the `empty` inspect, the ammo check or
the special attack.

**Special attack** works like any other attack:

- It can't start while firing, reloading or in melee, until the playing animation allows a new action (its `initiateStart`
  annotation). It can start from a sprint, like melee.
- Fire, reload and aim can only cut it short after an `initiateStart` annotation in the animation. Without one, it plays to the end. An `AttackEnd` annotation ends it early.
- `weaponFire` fires the weapon. `weaponSwing` followed by `hitFrame` strikes, as in `WPNMelee`.
- **Tip:** a `weaponFire` placed after `weaponSwing`/`hitFrame` does nothing, unless an `attackState.Enter` annotation
  comes between them. Or simply put `weaponFire` first.
- To fire a different ammo during the attack, use [`MWB_WeaponFireAmmo`](#fire-another-ammo-mwb_weaponfireammo)
  rather than the Papyrus `Weapon.Fire()`.

**The weapon needs** the animations for the keys it turns on: `WPNInspect.hkx`, `WPNAmmoCheck.hkx`, `WPNSpecialAttack.hkx`,
plus `WPNInspectEmpty.hkx` / `WPNAmmoCheckEmpty.hkx` with `"empty": true`.

### Ammo check display

While `WPNAmmoCheck` (or `WPNAmmoCheckEmpty`) plays, the HUD shows a magazine icon and how full the magazine is. This little widget
points at the weapon's magazine and follows it during the animation:

| Magazine | Shows |
|---|---|
| Full, with a round in the chamber ([Bullet in the chamber](#bullet-in-the-chamber)) | *Full +1* |
| Full | *Full* |
| More than half | *More than half* |
| Half (with an odd capacity, either of the two middle counts) | *Half* |
| Less than half | *Less than half* |
| Empty | *Empty* |

- It is always on for every weapon with `ammoCheck`, in the HUD color, in the game's language.
- The icon follows the weapon's keywords (an OMOD's count): a cell for energy weapons (`WeaponTypeLaser`,
  `WeaponTypePlasma`, `WeaponTypeGammaGun`, `WeaponTypeCryolator`, or ammo with a charge, like fusion cores), an ammo
  can for `WeaponTypeHeavyGun`, a pistol magazine for `WeaponTypePistol` (without `WeaponTypeRifle`), and a rifle
  magazine for everything else. The rounds left are lit.
- It points at `WeaponMagazine`, or at the `bone` you set. If the weapon has no node by that name, or the node is off
  the screen, it points at the HUD's ammo counter instead.
- Players can turn on *Ammo check on every gun* (Dear Modding UI, page *Interface*): the *Check ammo* hotkey then also works
  with weapons without `ammoCheck`, showing only the display, without an animation, for a moment.
- By default it shows for the whole animation. To choose the moments, put an `MWB_AmmoCheckShow` annotation where it should
  appear (for example, when the magazine comes into view) and an `MWB_AmmoCheckHide` where it should fade out. Without
  `MWB_AmmoCheckShow`, it shows from the start of the animation.
- The HUD's ammo counter lights up along with it.

---

## Slide lock

*First and third person, player only.* MWB has a slide lock that kicks in whenever the magazine reaches 0. It moves and rotates the
bones that you choose, so the slide or bolt stays back like in a real gun, and releases them as soon as a round is loaded. You don't
need any new animation for it.

```json
{
    "plugin": "MyWeapons.esp",
    "keyword": "AnimsMyPistol",
    "slideLock": {
        "bones": [
            { "name": "WeaponBolt", "y": -10 },
            { "name": "WeaponExtra1", "pitch": -25 }
        ],
        "disableInEmptyReloads": true,
        "blendIn": 0.05,
        "lockSound": "MyPistolSlideLock",
        "releaseSound": "MyPistolSlideRelease",
        "hideBones": [ "MagazineRounds" ]
    }
}
```

**OBS**: `"slideLock": true` is not enough, since it needs at least one bone.

| Option | Default | Description |
|---|---|---|
| `bones` | (required) | The bones to move. See below. |
| `disableInEmptyReloads` | `false` | `true`: the bones go back while a reload that started empty plays, and the `hideBones`/`showBones` nodes return to normal, so the reload shows the weapon exactly as you animated it (a magazine you hide while locked shows again for the reload). `false`: they stay as locked until the reload loads a round. |
| `disableInFireLast` | `false` | `true`: the slide locks (bones, lock sound and hidden nodes) only after the last shot animation (`WPNFireLastReady`, `WPNFireLastSighted`, `WPNFireLastReadySlave`) ends, for a last shot animation that already locks the slide. `false`: it locks as the last round is fired, while the animation plays. |
| `blendIn` | `0` | Seconds to move the bones into place (0: at once). |
| `blendOut` | `0` | Seconds to move them back. |
| `lockSound` | none | Sound (SNDR) played when the slide locks: the last round is fired. The editor ID, a FormID with `0x` in the entry's `plugin`, or `"Plugin.esp|0x000801"` for a sound in another plugin. Not found: the slide lock of the entry is skipped, with a warning in the log. |
| `releaseSound` | none | Sound played when the slide is released: a round is loaded. Same format. `disableInEmptyReloads` does not change when the sounds play. |
| `hideBones` | none | Names of nodes hidden while the slide is locked, with everything under them: for example the rounds of the magazine. Bones of the skeleton or nodes of the weapon's NIF, first and third person. |
| `showBones` | none | Names of nodes shown only while the slide is locked (hidden the rest of the time). A name can't be in both lists. |

Each bone:

| Key | Default | Description |
|---|---|---|
| `name` | (required) | The bone's name: `WeaponBolt`, `WeaponMagazine`, `WeaponOptics1`, `WeaponTrigger`, `WeaponExtra1`... |
| `x`, `y`, `z` | `0` | Distance added to the bone's animated position, in its parent's space and units (the Translation NifSkope shows). |
| `pitch`, `roll`, `yaw` | `0` | Degrees added to the bone's animated rotation, around its own X, Y and Z axes (X right, Y forward, Z up), in that order. If it turns the wrong way, flip the sign. |

**Tips**

- The values are added on top of the animation. The firing animation of the last shot already moves the slide back, so for a moment
  the slide moves twice as far. You can hide that with a short `blendIn`, about as long as the slide's recoil.
- With the [last shot](#last-shot) animations (`fireLast`), the slide locks while they play. If your animation already shows the slide
  locking back, use `disableInFireLast` so the slide lock only takes over at the end of it. `blendIn` makes that change smoother.
- To find the bone names, turn on *Detailed log* (`bVerboseLog=true` in `MWB.ini`): `MWB.log` lists the weapon's bones when it is drawn,
  and says which ones your entry found.

---

## Weapon mode switch

Your weapon can change how it works in the player's hands with the press of a key, without having to be drawn again: semi-automatic to
automatic, a rifle that becomes a charged weapon, another barrel, another ammo, another sight. A mode is just a list of weapon mods
(OMOD) from your plugin. MWB swaps them and nothing else, so everything that a mode changes is in your mods.

```json
{
    "plugin": "MyWeapons.esp",
    "keyword": "AnimsMyRifle",
    "weaponModeSwitch": {
        "modes": [
            { "name": "Semi-automatic", "parts": [ "0x000810" ] },
            { "name": "Automatic", "parts": [ "0x000811" ] },
            { "name": "Charged", "parts": [ "0x000812", "0x000813" ], "when": { "hasPerks": [ "0x000820" ] } }
        ]
    }
}
```

Each press goes to the **next mode of the list**, in order, and back to the first one after the last. A mode whose `when` doesn't pass is
skipped. You can have as many modes as you want, two at least.

| Option | Default | Description |
|---|---|---|
| `modes` | required | The modes, in the order that the key goes through them. |
| `animation` | `true` | Where `WPNSwitchWeaponMode` plays, see [below](#how-the-animation-works). `true` is first person only and `false` is nowhere. |
| `blend` | `0` | Seconds to move from the `bones` of one mode to the other's. |

Each mode takes:

| Key | Default | Description |
|---|---|---|
| `name` | `"mode 1"`, `"mode 2"`... | The name of the mode in the log and in the Papyrus events. |
| `parts` | required | The weapon mods of the mode, one per attach point at most. `[]` is the weapon without the mods of the other modes. |
| `when` | none | Conditions to enter the mode, the same ones of the [Animation Replacer](#animation-replacer) (except `chance` and `actorGraph`). Without it, the mode is always available. |
| `leaveWhen` | none | Conditions for the weapon to leave the mode by itself. It goes to the first mode of the list that is available. |
| `bones` | none | Bones to move while the weapon is in the mode, with the same keys as in [Slide lock](#slide-lock). Useful for the fire selector. |

**Semi-automatic and automatic**

Make one weapon mod for each mode, in an attach point of your own that is in the weapon's *Attach Parent Slots*, and without a
recipe if it shouldn't be at the workbench:

- **Automatic:** set *IsAutomatic* to true and **add** the keywords `s_30_Auto` (the looping fire sound) and `WeaponTypeAutomatic` (the perks).
- **Semi-automatic:** set *IsAutomatic* to false and **remove** the same two keywords.
- Change anything else that you want in them, such as the fire rate, damage or recoil. If another mod of the weapon also changes one of
  these values, the one with the highest priority wins.
- The weapon needs the firing animations of both modes: `WPNFireSingleReady` and `WPNFireSingleSighted` (and their variants) for
  semi-automatic, and `WPNFireAutoReadyForward`, `WPNFireAutoReadyBack` and `WPNFireAutoSighted` for automatic, with their
  `WPNAfterJiggle*` additives.

**Hotkey:** players bind a key to *Switch weapon mode* in Dear Modding UI's hotkey manager. Your mod can also call
`MWB.SwitchWeaponMode()`, which returns `True` if the switch started.

#### How the animation works

The weapon can switch in any camera. Choose where it plays your `WPNSwitchWeaponMode`:

```json
"animation": { "firstPerson": true, "thirdPerson": true, "powerArmor": true }
```

| Key | Default | Where the animation is |
|---|---|---|
| `firstPerson` | `true` | The weapon's first person folder, with or without Power Armor. |
| `thirdPerson` | `false` | The weapon's third person folder. |
| `powerArmor` | `false` | The weapon's third person Power Armor folder. |

Where it is `false`, the weapon switches at once, also while aiming, and the player has to wait one second between two switches. Only turn
on a key if the weapon has the animation, or the player sees a broken pose.

- Put an `MWB_SwitchWeaponMode` annotation where the switch should happen (for example, when the thumb flips the selector).
  Without the annotation, the weapon switches when the animation ends.
- In first person it plays like the inspect: only from the hip idle, footsteps keep playing while walking, and it blends back to the idle when it ends.
- In third person it plays like the bolt charge: the same animation is used standing, walking and sneaking, and the weapon's own parts move with it.
- Sounds that are annotated in the animation don't play when the weapon switches at once. Play them from the `MWB_WeaponModeSwitched` event if you need them.
- If the player fires, aims, reloads, melees or sprints before the switch, the animation is cut short and the weapon **doesn't** switch.

**Good to know**

- The mode is kept in the save, and in a weapon that is dropped or stored, because it is an ordinary weapon mod.
- The current mode is the one whose `parts` are all on the weapon. If two fit, the one with more parts.
- If only one mode uses an attach point, leaving it takes the mod out and leaves the place empty. To get the original mod back, list it
  in the other mode.
- The magazine keeps its rounds, up to the new capacity. If the mode changes the ammo, the magazine comes in full with the new one,
  from what the player carries.
- The weapon doesn't switch while firing, reloading, charging a shot or doing a melee attack.
- A mod with another `Anims*` keyword doesn't change the animations. Use the [Animation Replacer](#animation-replacer) with
  `hasKeywords` for that.

**Papyrus events**

```papyrus
RegisterForExternalEvent("MWB_WeaponModeSwitched", "OnSwitched")
RegisterForExternalEvent("MWB_WeaponModeUnavailable", "OnUnavailable")

Function OnSwitched(Weapon akWeapon, String asFrom, String asTo, Int aiRoundsBefore, Int aiCapacityBefore)
Function OnUnavailable(Weapon akWeapon, String asMode)
```

`OnSwitched` runs after every switch. `OnUnavailable` runs when the player asks for a switch and no other mode is available, so you
can tell them what is missing. `MWB.SetLoadedRounds(3)` puts that many rounds in the magazine, never more than the player carries.
If your mode depends on something that only your mod knows, such as kills, count it in your script and write it to a global that `when` checks.
The weapon itself can show it, with [`weaponGraphEvents`](#events-by-conditions-weapongraphevents).

---

## Block reload

`"blockReload": true` stops the weapon from reloading, with the button or by itself. Drawing it again doesn't fill
the magazine either: it comes back with the rounds it had. Use it with a keyword that one of your weapon
mods adds, so it only counts while that mod is on. Give the player a way out when the magazine is empty, such as a `leaveWhen` with
`"currentLoadedAmmo": { "equalTo": 0 }`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "MyChargedMode", "blockReload": true }
```

---

## Shots: overpenetration, ricochet and instant hit

*Player and NPCs, first and third person.* These features change what a shot does when it lands, and they don't need any animation.
The keyword can come from the weapon or from an OMOD, so you can give any of them to a barrel or a magazine:

```json
{ "plugin": "MyWeapons.esp", "keyword": "MyArmorPiercingMagazine", "overpenetration": true },
{ "plugin": "MyWeapons.esp", "keyword": "MyRicochetMagazine", "ricochet": true },
{ "plugin": "MyWeapons.esp", "weapon": "0x000801", "instantHit": true }
```

| Key | What it does |
|---|---|
| `overpenetration` | The shot goes through the actors it hits, up to three impacts, with full damage on each, and stops at the first wall or object. |
| `ricochet` | The shot bounces once off anything that is not an actor. The bounce does half the damage. |
| `instantHit` | A projectile that sticks where it lands (PROJ type **Arrow**) hits at once, like a bullet, instead of flying there. The model still sticks where it lands. Other projectile types ignore it. |

- You can use the three of them in the same weapon.
- They work with bullets (hitscan projectiles) and with projectiles of the **Missile** and **Arrow** types.
- They don't work with grenades, flames, continuous beams and projectiles of spells. Projectiles with an explosion are also left out,
  but for overpenetration this only applies to the Missile and Arrow types.
- An Arrow projectile that goes through several targets leaves its model only where the shot ends.
- In V.A.T.S., shots don't bounce, an `instantHit` projectile flies as usual, and a Missile or Arrow doesn't go through
  its target.

---

## Quick reload

*Player only, first and third person.* The emptier the magazine, the faster the reload. It takes the usual time with a full magazine,
80% of it with an empty one and something in between for the rest. The speed is set when the reload starts, and you don't need any
animation for it.

```json
{ "plugin": "MyWeapons.esp", "keyword": "MyLightMagazine", "quickReload": true }
```

---

## Weapon inertia

*First person only.* The player can enable weapon inertia in MWB's menu, which makes every weapon lag behind or move ahead when they look
around, move, jump and land. You don't need an entry for that. This key only gives your weapon its own weight and direction:

```json
{ "plugin": "MyWeapons.esp", "weapon": "0x000801", "viewmodelInertia": { "weight": 1.8, "lead": false } }
```

| Option | Default | Description |
|---|---|---|
| `weight` | `1.0` | From `0.25` to `4.0`. A heavy weapon moves more and takes longer to settle, and a light one moves less and settles quickly. |
| `lead` | the player's choice | `true`: the weapon moves ahead of the camera and of the player's movement. `false`: it lags behind. The strength is still the player's. |

- Nothing changes while the player has weapon inertia disabled.
- An [exclusion](#exclusions) with `viewmodelInertia` keeps the weapon still.
- **It requires MWB 3.5.** Older versions don't know this key and skip the whole file, so tell your players which version they need.

---

## Wall proximity

*First person only.* The player can enable wall proximity in MWB's menu, which pulls every weapon back when it gets too close to walls and
objects. MWB measures the length of your weapon on its own, from the `Weapon` bone to the node where the shots come from, so you don't need an
entry for that. This key is only for weapons that pull back too early or too late:

```json
{ "plugin": "MyWeapons.esp", "weapon": "0x000801", "wallProximity": { "length": 45 } }
```

| Option | Default | Description |
|---|---|---|
| `length` | measured | From `0` to `150` game units, from the `Weapon` bone to the muzzle. |

- With `bVerboseLog=true`, the log says how long each weapon is, or `no muzzle found` if it couldn't be measured (MWB then uses 25).
- Nothing changes while the player has wall proximity disabled.
- An [exclusion](#exclusions) with `wallProximity` keeps the weapon in place.
- **It requires MWB 3.5.** Older versions don't know this key and skip the whole file, so tell your players which version they need.

---

## Hit reaction

*First person only.* The player can enable hit reactions in MWB's menu, which push every weapon away from the direction of the hits they
take. You don't need an entry for that. This key only makes your weapon react more or less than the others:

```json
{ "plugin": "MyWeapons.esp", "weapon": "0x000801", "hitReaction": { "strength": 0.5 } }
```

| Option | Default | Description |
|---|---|---|
| `strength` | `1.0` | From `0` to `4.0`. It multiplies the reaction, so a lower value suits a heavy weapon. |

- Nothing changes while the player has hit reactions disabled.
- An [exclusion](#exclusions) with `hitReaction` keeps the weapon still when the player is hit.
- **It requires MWB 3.5.** Older versions don't know this key and skip the whole file, so tell your players which version they need.

---

## Animation replacer

*Player only, first and third person, including Power Armor.* With MWB you can replace the weapon's animations in real time based on a
set of conditions. Think of it as MWB's version of Skyrim's Open Animation Replacer. You can have a different reload every time, an
idle with variations or another firing animation for the last rounds in the magazine.

You don't have to change anything in your plugin, your subgraph or your `AnimTextData`. MWB loads the new files on its own, and they
can come from any folder, even from another weapon's.

`animationReplacements` is a list of rules in the weapon's entry. You can read each rule as a sentence: *replace* this animation *with*
this file *when* these conditions pass.

```json
{
    "plugin": "MyWeapons.esp",
    "keyword": "AnimsMyPistol",
    "animationReplacements": [
        {
            "replace": "WPNReload",
            "with": [
                "Actors/Character/_1stPerson/Animations/MyPistol/Reloads/WPNReloadA.hkx",
                "Actors/Character/_1stPerson/Animations/MyPistol/Reloads/WPNReloadB.hkx",
                "Actors/Character/_1stPerson/Animations/MyPistol/Reloads/WPNReloadC.hkx"
            ],
            "variantOrder": "sequential"
        },
        {
            "replace": "WPNFireSingleReady",
            "with": "Actors/Character/_1stPerson/Animations/MyPistol/FireLowAmmo.hkx",
            "when": { "currentLoadedAmmo": { "lessOrEqual": 3 } }
        }
    ]
}
```

| Key | Default | Description |
|---|---|---|
| `replace` | required | The animation to replace, by the name of the animation file it plays, without folder or extension (`"WPNReload"`, `"WPNIdleReady"`). Upper and lower case don't matter. |
| `with` | required | The animation to play instead, relative to `Meshes`. A list plays variants: each item is a path, or `{ "file": "...", "weight": 2 }` to make it come up more often (whole numbers, 1 or more). |
| `variantOrder` | `"random"` | With a list in `with`: `"random"` picks by weight each time the animation plays; `"sequential"` plays them one after the other, in a cycle (weights are ignored). |
| `pickAgainEachLoop` | `false` | For looping animations (idles): pick again on every loop, not only when the animation starts. |
| `recheckWhilePlaying` | `false` | Check the conditions while the animation plays, and switch in the middle when another rule (or none: the weapon's own animation) should play. |
| `blendSeconds` | see text | Seconds to blend from the old pose to the new one when the animation switches (0 to 5). Default `0.25` for a switch in the middle and `0` (a cut) for `pickAgainEachLoop`. |
| `when` | none | When the rule counts (below). Without it, the rule always counts. |

**Paths**

- Under a folder named `Animations`, which decides the graph the file plays in:
  `Actors/Character/_1stPerson/Animations/...` is first person, `Actors/Character/Animations/...` third person,
  `Actors/PowerArmor/_1stPerson/Animations/...` and `Actors/PowerArmor/Animations/...` the same in Power Armor. A file
  only plays in its own graph, so one rule can list files for several graphs, or you can write one rule per graph.
- **Separate folders with `/`** (or `\\`). A single `\` is not valid JSON and the whole file is skipped.
- `Data/` or `Meshes/` at the start and the `.hkx` extension are optional.

**Conditions in `when`** (all of them must pass):

| Condition | Description |
|---|---|
| `hasKeywords` | A list of `{ "subject": "weapon" or "actor", "keywords": [ ... ] }`. The subject must have **all** of them. The weapon includes its mods; `actor` is the player, race included. |
| `doesNotHaveKeywords` | The same format. The subject must have **none** of them. |
| `currentLoadedAmmo` | Rounds in the magazine right now: `lessThan`, `lessOrEqual`, `equalTo`, `greaterOrEqual`, `greaterThan`. Several can be used together, such as `{ "greaterOrEqual": 1, "lessOrEqual": 5 }`. |
| `magazinePercent` | How full the magazine is, from 0 to 100, with the same comparisons: `{ "lessOrEqual": 50 }` is half a magazine or less, whatever its size. |
| `reserveAmmo` | Rounds of the loaded ammo the player carries outside the magazine, with the same comparisons. |
| `globals` | A list of `{ "global": "0x000832", "greaterThan": 0 }`, with the same comparisons. Give globals by FormID. |
| `ammoTypes` | A list of ammo. The weapon must have one of them loaded. |
| `fireMode` | `"automatic"` or `"semiAutomatic"`. Follows the weapon's mods. |
| `isAiming` | `true` while aiming down the sights (also firing from them), `false` from the hip. |
| `isSprinting`, `isTacticalSprinting`, `isSliding`, `isSneaking`, `isMoving`, `isJumping`, `isSwimming`, `isInCombat` | `true` or `false`: the player must be (or not be) in that state. `isTacticalSprinting` and `isSliding` are the tactical sprint and the slide of MWB. `isMoving` is the player pushing the movement keys or stick. |
| `movementDirection` | A list of `"forward"`, `"backward"`, `"left"`, `"right"`. The player must be moving to one of them. A diagonal counts for both sides. |
| `hasPerks` | A list of perks, each a perk or `{ "perk": "...", "minimumRank": 2 }`. The player must have **all** of them (rank 1 or the rank asked, or higher). |
| `hasMagicEffects` | A list of magic effects. **All** of them must be active on the player (chems, food, spells, perk effects). |
| `actorValues` | A list of `{ "actorValue": "ActionPoints", "lessThan": 30 }`, with the same comparisons. The actor value goes by editor ID (`"Health"`, `"ActionPoints"`, `"Agility"`...). The current value counts, buffs and damage included. |
| `graphVariables` | A list of variables of the player's behavior graph, each `{ "name": "...", "type": "bool", "isTrue": true }` or `{ "name": "...", "type": "int" or "float", "greaterThan": 0.5 }` with the same comparisons. A variable the graph doesn't have fails. |
| `matchesConditionsOf` | A list of idles (IDLE), perks (PERK) or magic effects (MGEF). The conditions you gave them in the Creation Kit must pass on the player, **all** of them. Use it for anything the keys here don't have. |
| `chance` | A percentage, more than 0 and up to 100. The rule only counts that often, rolled when the animation starts (and on each loop with `pickAgainEachLoop`). |
| `anyOf` | A list of condition blocks, written like `when`. **At least one** of them must pass. |
| `noneOf` | The same format. **None** of them may pass. |
| `actorGraph` | Where the rule plays (below). Without it, everywhere. |

**Forms** (keywords, ammo, perks, magic effects, the forms of `matchesConditionsOf`) go by:

- editor ID: `"AnimsMyPistol"`;
- FormID in the entry's `plugin`: `"0x000801"`;
- FormID in another plugin: `"Fallout4.esm|0x04A09F"`.

Keywords, ammo and actor values work by editor ID. **Give perks and magic effects by FormID:** the game doesn't keep
the editor ID of most forms, so it works in one setup and fails in another.

**`anyOf` and `noneOf`** take blocks with the same conditions as `when`, also `anyOf` and `noneOf` inside them.
`actorGraph` and `chance` only go directly in `when`.

```json
"when": {
    "isSneaking": true,
    "anyOf": [
        { "magazinePercent": { "lessOrEqual": 50 } },
        { "hasMagicEffects": [ "Fallout4.esm|0x248900" ] }
    ],
    "noneOf": [ { "isInCombat": true } ]
}
```

This one means: the player is sneaking, **and** has half a magazine or less **or** is under the effect of Jet, **and** is not in combat.

**`actorGraph`**

```json
"actorGraph": {
    "player": { "firstPerson": true, "thirdPerson": false },
    "powerArmor": { "firstPerson": true, "thirdPerson": false }
}
```

- `player` is the player out of Power Armor, `powerArmor` the player in it. Each takes `true` (both persons) or
  `{ "firstPerson", "thirdPerson" }`.
- NPCs always play their own animations: replacements are for the player only.
- With `actorGraph`, only what it turns on counts: anything left out is off.
- It filters the files of the rule by their folder: with `"player": { "firstPerson": true }`, only the files under
  `_1stPerson` play, and only for the player.

**Which rule plays**

- The entry decides the weapons, as for every feature: rules of entries naming the weapon come first, then form lists
  with the weapon, keyword entries, form lists with a keyword, and [global rules](#global-rules) last. Inside each,
  the order of the files and of the list.
- The first rule whose conditions pass **and** that has a file for the graph the animation plays in wins. If none does, the
  weapon's own animation plays.
- A `"sequential"` rule keeps one cycle for everyone who uses it. Two rules (first and third person, or an empty and a
  tactical reload) keep two cycles.

<a id="global-rules"></a>**Global rules: any weapon, or none**

An entry without `keyword`, `weapon` or `formList` holds global rules, which count with any weapon and even without one. Use them to
replace the animations that every weapon shares (a third person run or an idle, for example) or the unarmed ones. `plugin` is
optional here too. If you use it, the entry only counts when that plugin is loaded.

```json
{
    "entries": [
        {
            "animationReplacements": [
                { "replace": "WPNReload", "with": "Actors/Character/Animations/MyAnimations/WPNReload.hkx",
                  "when": { "actorGraph": { "player": { "thirdPerson": true } }, "isSneaking": true } }
            ]
        }
    ]
}
```

- Only `animationReplacements` works in a global entry: an entry without a weapon, keyword or form list that turns on
  another feature is skipped, and `MWB.log` says why.
- They are tried after every rule tied to the weapon, so a weapon's own rule for the same animation wins when it passes.
- A global rule replaces that animation in every graph that plays it, for every weapon. Narrow it with `actorGraph` and with
  `hasKeywords` / `doesNotHaveKeywords` on the weapon.
- With no weapon in hand, the weapon conditions (`hasKeywords` on the weapon, the ammo and magazine conditions,
  `ammoTypes`, `fireMode`) never pass, and `doesNotHaveKeywords` on the weapon always passes.
- Animations started by idles (IDLE records) are not replaced.

**Example: reloads that change every time, in both persons**, as Cyberpunk 2077 does:

```json
"animationReplacements": [
    { "replace": "WPNReload", "variantOrder": "sequential",
      "with": [ "Actors/Character/_1stPerson/Animations/MyPistol/Reloads/Variant1/WPNReload.hkx",
                "Actors/Character/_1stPerson/Animations/MyPistol/Reloads/Variant2/WPNReload.hkx" ],
      "when": { "actorGraph": { "player": { "firstPerson": true } } } },
    { "replace": "WPNReload", "variantOrder": "sequential",
      "with": [ "Actors/Character/Animations/Weapon/MyPistol/Reloads/Variant1/WPNReload.hkx",
                "Actors/Character/Animations/Weapon/MyPistol/Reloads/Variant2/WPNReload.hkx" ],
      "when": { "actorGraph": { "player": { "thirdPerson": true } } } }
]
```

**Example: a burst that changes in the middle** when the magazine gets low:

```json
{ "replace": "WPNFireAutoSighted", "with": "Actors/Character/_1stPerson/Animations/MyRifle/FireAutoLowAmmo.hkx",
  "recheckWhilePlaying": true, "blendSeconds": 0.25, "when": { "currentLoadedAmmo": { "lessOrEqual": 5 } } }
```

**Good to know**

- Some states blend two animations: the first person automatic fire from the hip is `WPNFireAutoReadyBack` and
  `WPNFireAutoReadyForward`, not `WPNFireAutoReady`. Replace the ones the weapon really plays.
- A replacement starts from its beginning, also when it switches in the middle of an animation.
- With `recheckWhilePlaying`, the conditions are checked again while the animation plays, but `chance` is not rolled
  again: the pick made when the animation started stays.
- The replacement should end like the animation it replaces (same last pose, the same annotations the behavior waits for,
  such as `reloadComplete`), or the next animation starts from a jump.
- A bad rule (no `replace` or `with`, a path outside `Animations`, a form that doesn't exist, a comparison that can
  never be true, an `actorGraph` with no file in the graphs it turns on) is skipped alone, and `MWB.log` says why. `MWB.log` also says how many rules were read and, with `bVerboseLog=true`, which file each animation played.
- **Older versions of MWB don't know `animationReplacements` and skip the whole file.** Put your
  rules in a file of their own (for example `MyWeapons - Animations.json`), so a player with an older version only
  misses the replacements.
- Rules can't be turned off by an [exclusion](#exclusions).

---

## Bullet in the chamber

*First and third person, every gun, no JSON, OFF by default.* When a reload starts with rounds left in the magazine, it fills the
magazine to its capacity plus one, because there is still a round in the chamber (30 becomes 31). Reloading from empty only fills it
to its capacity, like in vanilla. The player can then reload the full magazine again to add the extra round.

It applies to the player's guns with a magazine, except:

- weapons with a [looped reload](#looped-reload) (one shell at a time);
- weapons that hold a single round;
- weapons whose ammo is a charged item (fusion cores);
- weapons in [Exclusions](#exclusions). **Give your revolvers, and any weapon without a chamber, an exclusion.**

---

## 3D scopes

*First person, every gun, no JSON, OFF by default.* A 3D scope is one that the player looks through without the vanilla scope view, like
the ones from See Through Scopes. MWB gives them what the vanilla scopes have: the aim sways, and holding your breath (Alt / L3)
steadies it. Your players can enable it with *Sway with 3D scopes* (`[AimWobble] b3DScopes`).

A scope counts as 3D when its scope mod:

- gives the weapon the vanilla keyword `HasScope` (`Fallout4.esm` `09F425`) or `CombatScopeKeyword` (`1AE34C`);
- and doesn't turn on the weapon's *Has Scope* flag (the one that opens the game's scope view).

**How it behaves**

- The sway is the game's own: it comes from the weapon's stability and the player's aim stability, perks and
  crouching. Like the game's scopes, a 3D scope takes 20% off the weapon's base stability, unless your scope mod
  already lowers it (then your value counts instead).
- While aiming through it, the sighted idle holds still, so only the sway moves the view.

---

## Bolt action timing

*First and third person, every gun with a bolt charge (the weapon's *Bolt Action* flag), no JSON.* After each shot, the bolt charge
(`WPNBoltChargeReady`/`Sighted`) starts when the firing animation reaches its bolt point, which is a fixed time **before its end**. This
means that the length of your firing animation decides when the pump or bolt starts moving. Make each one **as long as the shot itself
plus the time below**, holding the last frame during the extra part.

| Person | Animation | Bolt point (before the animation's end) |
|---|---|---|
| 1st | `WPNFireSingleReady` | 0.5 s |
| 1st | `WPNFireSingleSighted` | 0.532 s |
| 3rd | `WPNFireSingleReady` | 0.6 s |
| 3rd | `SneakWPNFireSingleReady` | 0.333 s |
| 3rd | `WPNFireSingleSighted` | 0.369 s |
| 3rd, Power Armor | `WPNFireSingleReady` | 0.6 s |

- In third person these are the **body** firing animations, in the weapon's third person folder (the `Player` one, and the
  Power Armor one), not `WPNFireSingleReadySlave`. The easiest way is the vanilla body animation with its last frame held
  longer. Keep its `weaponFire` annotation (frame 0 or 1).
- Keep the bolt point close after the weapon's *Attack Delay*: the player can fire again from the Attack Delay on,
  and a shot before the bolt point skips the bolt charge (as in vanilla first person).
- Without these animations the vanilla ones play: in third person the bolt charge starts about 0.07 s after the shot.
- In vanilla, third person ignores the bolt point and starts the bolt charge on the shot itself. MWB makes it wait, like first person does.

---

## Arm animations

*First person.* With MWB you can have custom IDLE animations applied to **only one arm**, without removing the weapon from the screen.
The weapon keeps playing its own animation, and the arm blends back to it at the end. For example, the left hand can leave the weapon
to use a phone and then grab it again. It works with guns and melee weapons.

This feature doesn't use the JSON file and isn't tied to any weapon. Your animation is a normal `.hkx` from any folder (no AnimTextData
needed), played with `PlayIdle` on an IDLE record:

| IDLE field | Value |
|---|---|
| Behavior Graph | `Actors\Character\_1stPerson\Behaviors\RootBehavior.hkx` (Power Armor: `Actors\PowerArmor\_1stPerson\Behaviors\PowerArmorFirstRoot.hkx`, in a separate IDLE) |
| Animation Event | one of the events below |
| Animation File | your `.hkx`, relative to `Meshes\` (e.g. `Actors\Character\_1stPerson\Animations\MyMod\UsePhone.hkx`) |
| Parent | none needed |

**OBS**: The Creation Kit doesn't list these events, because MWB only adds them to the behaviors while the game is running. Create the
IDLE in the Creation Kit with any event, then change its **`ENAM - Animation Event`** to one of the events below in FO4Edit
(`dyn_MWB_LeftArmLocked`, for example). If you save that IDLE in the Creation Kit again, check the event in FO4Edit afterwards, since the
Creation Kit may replace an event that it doesn't know.

| Event | Arm | While it plays |
|---|---|---|
| `dyn_MWB_LeftArm` | left | The weapon works as usual: fire, aim, reload, sprint. |
| `dyn_MWB_RightArm` | right | The same. |
| `dyn_MWB_LeftArmLocked` | left | The weapon is held still: no new firing, aiming, reloading, melee or grenades (with a melee weapon: no attacks, blocking or grenades). Walking, sprinting, jumping and crouching still work. |
| `dyn_MWB_RightArmLocked` | right | The same. |
| `dyn_MWB_LeftArmWithCamera`, `dyn_MWB_RightArmWithCamera`, `dyn_MWB_LeftArmWithCameraLocked`, `dyn_MWB_RightArmWithCameraLocked` | as named | The same as the ones above, and the view also follows the animation's `Camera` and `Camera Control` bones. |

```papyrus
Game.GetPlayer().PlayIdle(MyArmIdle)
```

**How it behaves**

- Each arm plays one animation at a time, so a left arm animation and a right arm animation can play together.
- On the same arm, a new animation interrupts the current one and starts over, unless one of the two is `Locked`. In that case the
  current one plays until its end and the new one is refused (`PlayIdle` returns `False`).
- They always start, even while firing, reloading or throwing a grenade. The `Locked` ones prevent the weapon from starting anything new
  **after** them, but a burst that is already being fired continues until the trigger is released. The others don't prevent anything, so
  the player can use something with the left hand while still firing with the right one, for example.
- `MWB.StopArmAnimation()` blends the arm back to the weapon at once.
- Switching weapons or holstering ends it.
- With no weapon out, while the weapon is being drawn, or with a weapon with its own behavior, the IDLE plays the
  vanilla way instead: the whole body, with the weapon lowered.

**Making the animation**

- Animate the first person skeleton (`Actors\Character\_1stPerson\CharacterAssets\skeleton.hkx`). The arm appears on
  screen exactly where you put it **relative to the `Camera` bone**, whatever the weapon is doing: animate it for the
  camera, not for a specific weapon.
- Key **every bone of the arm**: collarbone, upper arm, the three forearm bones, hand, the two upper twist bones, all
  fingers, and the hand's `AnimObject` bones (`AnimObjectL1`–`L3` / `R1`–`R3`). An arm bone without keys snaps to the
  reference pose. The *WithCamera* events also use `Camera` and `Camera Control`: key them too.
- The rest of the body comes from the weapon's animation. **The weapon follows the right hand**, so a right arm
  animation carries the weapon with it. On a two-handed weapon, the left hand stays where it was.
- The blend in and out take 0.1 s each, and the blend out starts 0.1 s before the end.
- Annotations work as in any animation: `SoundPlay.<sound>`, and `AnimObjLoad.<ANIO>` / `AnimObjDraw.<ANIO>` for a prop
  in the hand. Give the ANIO record the unload event `AnimObjUnequip`, as the vanilla ones have, so the prop is removed
  when the arm returns to the weapon (with both arms playing, when the second one returns).

---

## Fire another ammo: `MWB_WeaponFireAmmo`

Fires any ammo from the barrel of the equipped weapon. The ammo is named by its editor ID:

```
MWB_WeaponFireAmmo.MyAmmoEditorID
```

It works for the player and for NPCs, and it doesn't use the JSON file. The shot:

- comes out of the weapon's muzzle, with its muzzle flash, mods and projectile count;
- always uses the ammo's own projectile, even if the weapon has a projectile override;
- does **not** play the weapon's fire sound (add a `SoundPlay` annotation for yours), does **not** use a round from the
  magazine, and never triggers a reload;
- gives no recoil: the aim does not kick and the spread does not grow;
- fires once per annotation, at any point of the animation. Add several to fire several shots.

Use it instead of the Papyrus `Weapon.Fire()`, which fires from the camera, without a muzzle flash, and uses a round.

- Works with guns, melee weapons, fists and no weapon out, in first and third person, including Power Armor. A weapon
  with its own behavior fires nothing.
- With a melee weapon, the shot starts at the weapon's muzzle node if it has one. With fists, no weapon out, or a
  melee weapon without a muzzle node, it comes from the camera for the player and from the character for an NPC,
  with no muzzle flash.
- The editor ID is not case sensitive. An unknown one is written to the log and fires nothing.

### From the left hand: `MWB_WeaponLeftFireAmmo`

```
MWB_WeaponLeftFireAmmo.MyAmmoEditorID
```

The same thing, but the shot starts at the character's `WeaponLeft` bone and goes where the weapon aims. With a weapon out, the muzzle
flash also plays at the left hand for that shot. With fists or no weapon out there is no flash. You can use both annotations in the same
animation.

---

## Use an item: `MWB_UseAlchemyItem`

Uses any ALCH item: a stimpak, food, a drink or any custom item that you make. In the vanilla stimpak animation, the `UseStimpak`
annotation is the moment when the healing starts and the stimpak leaves the inventory. `MWB_UseAlchemyItem` does the same for **any**
item, named by its editor ID:

```
MWB_UseAlchemyItem.MyItemEditorID
```

The item comes from the inventory of whoever is playing the animation, the player or an NPC. It doesn't use the JSON file.

**Setup**

1. Add the vanilla keyword `PlayAnimOnItemUse` (`Fallout4.esm` `184C3D`) to the item (ALCH). Without it, the game uses
   the item at once and plays no animation.
2. Add an IDLE for each person, built like the vanilla Stealth Boy ones (`1stPUseStealthBoy`, `3rdPUseStealthBoy`):

   | IDLE field | First person | Third person (player and NPCs) |
   |---|---|---|
   | Parent | `1stPActivateRoot` (`083820`) | `3rdPActivateRoot` (`0B1CF8`) |
   | Condition | `GetIsID` your item `== 1`, run on **Target** | the same |
   | Behavior Graph | `Actors\Character\_1stPerson\Behaviors\RootBehavior.hkx` | `Actors\Character\Behaviors\RaiderRootBehavior.hkx` |
   | Animation Event | `dyn_ActivationAllowMovement`, or an [arm animation](#arm-animations) event | `dyn_ActivationAllowMovement` |
   | Animation File | your `.hkx`, relative to `Meshes\` | your `.hkx`, relative to `Meshes\` |

   An arm animation event is set in FO4Edit, not in the Creation Kit (see [Arm animations](#arm-animations)).

3. Put the `MWB_UseAlchemyItem.<editor ID>` annotation in the animation, at the moment the item should take effect.

**When the item is used**

- From the favorites (quick keys), or by an NPC: the animation plays, and the item is used at the annotation.
- From the Pip-Boy: the animation plays when the Pip-Boy closes, and the item is used at the annotation (like the
  vanilla Stealth Boy). The vanilla stimpak is the exception, as in the base game: the Pip-Boy uses it at once.
- If no IDLE matches (for example, no third person IDLE and the player is in third person), the game uses the item at
  once, without an animation.
- In Power Armor, the base game has no animation for using an item on yourself, so items are used at once. To animate
  one there, add IDLEs for the Power Armor graphs too (`Actors\PowerArmor\_1stPerson\Behaviors\PowerArmorFirstRoot.hkx`
  and `Actors\PowerArmor\Behaviors\PowerArmorBehavior.hkx`).

**Notes**

- The editor ID is not case sensitive. An unknown one is written to the log. If the character has none of the item
  left, nothing happens.
- One item per annotation. Don't also leave the vanilla `UseStimpak` or `UseStealthBoy` in the animation: each of them
  uses an item too.
- Works with guns, melee weapons, fists and no weapon out, in first and third person, including Power Armor. With a
  weapon that has its own behavior, the item is still used, but when the animation ends instead of at the annotation.
- An animation cut short before the annotation uses nothing.

---

## Cast a spell: `MWB_CastSpell`

Casts any spell (SPEL), like a fireball or just something to run a magic effect on yourself. The spell is cast by whoever is playing the
animation, the player or an NPC, and is named by its editor ID:

```
MWB_CastSpell.MySpellEditorID
```

You don't need anything else: no JSON, keyword, IDLE or inventory item. It works in any animation (an IDLE, a weapon's, a reload...).

The spell is cast like the Papyrus `Spell.Cast(character)`:

- at once, from the character, at full strength;
- with no target: a **Self** spell affects the character, an **Aimed** spell fires its projectile forward, and a
  **Target Actor** spell finds no target;
- abilities, addictions and diseases can't be cast this way (the log says so): use the Papyrus `AddSpell` for those.

**Notes**

- The editor ID is not case sensitive. An unknown one is written to the log and casts nothing.
- One spell per annotation. To cast two, use two annotations.
- Works in the same places as `MWB_UseAlchemyItem`, and a weapon with its own behavior also casts when the animation
  ends. An animation cut short before the annotation casts nothing.

---

## Your own annotations: `MWB_Event`

*For advanced users only. It requires your own F4SE plugin.* Any annotation that starts with `MWB_Event.` is sent to your plugin, from every
behavior that MWB ships (guns, melee, fists, no weapon out, first and third person, Power Armor). You can name the rest as you like:

```
MWB_Event.MyMod_ThrowKnife
```

MWB does nothing with it. Your plugin receives it as a `BSAnimationGraphEvent` on the actor, like
`weaponFire` or `SoundPlay`:

| Field | Value |
|---|---|
| `tag` | `MWB_Event` (compare it without case) |
| `payload` | everything after the first dot: `MyMod_ThrowKnife` |

- Start your payloads with a prefix of your own, so they never clash with another mod's.
- With `bVerboseLog=true`, each one that arrives is written to `MWB.log`, to check your animation.
- Papyrus can't read the payload: `RegisterForAnimationEvent` only gets the event name.

---

## More rounds in the magazine: `MWB.LoadRounds`

```papyrus
MWB.LoadRounds(4)
```

Moves up to that many rounds from the player's reserve to the magazine of the equipped gun, even past its capacity. It never creates
ammo, so it does nothing when there are no rounds left in the reserve.

---

## Events by conditions: `weaponGraphEvents`

Sends events to the behavior of the weapon's model by conditions, without a script: lights that count kills, a display that changes with
the ammo, a part that glows while a perk is on. To send an event from your own script instead, use the vanilla function
`Game.GetPlayer().PlaySubGraphAnimation("MyGlowOn")`. `MWB.NotifyWeaponGraph` did the same thing and was removed in 3.6.

```json
"weaponGraphEvents": [
    { "event": "MyLightsOff", "when": { "globals": [ { "global": "0x000830", "equalTo": 0 } ] } },
    { "event": "MyLightsOn", "when": { "globals": [ { "global": "0x000830", "greaterThan": 0 } ] } }
]
```

| Key | Default | Description |
|---|---|---|
| `event` | required | The name of the event in the weapon's behavior. |
| `when` | none | The same conditions of the [Animation Replacer](#animation-replacer) (except `chance` and `actorGraph`). Without it, the event is sent when the weapon is drawn. |

- The event is sent when its conditions start to pass. Nothing is sent when they stop, so give the opposite state an event of its own.
- The events whose conditions pass are sent again when the weapon is drawn or one of its mods changes, so the same one can arrive twice.
- The conditions are checked ten times per second.

---

## Animations

All the animations that you can add to a weapon, by feature. Put them next to the weapon's other animations and
[generate its AnimTextData](#before-you-start) again (recommended).

| Animation | Feature | Person |
|---|---|---|
| `WPNReloadCropped` | [Looped reload](#looped-reload) | 1st, 3rd |
| `WPNReloadReserve` | [Tactical reload](#tactical-reload) | 1st, 3rd (with `thirdPerson`) |
| `WPNReloadReserveCropped` | Looped + tactical reload | 1st, 3rd |
| `WPNReloadSighted`, `WPNReloadSightedCropped`, `WPNReloadReserveSighted`, `WPNReloadReserveSightedCropped` | [Sighted reload](#sighted-reload) | 1st |
| `WPNAimDownSightIn`, `WPNAimDownSightOut` | [Aim in and aim out](#aim-in-and-aim-out) (both) | 1st |
| `WPNFireLastReady`, `WPNFireLastSighted` | [Last shot](#last-shot) | 1st |
| `WPNFireLastReadySlave` | [Last shot](#last-shot) with `thirdPerson` | 3rd |
| `WPNSprintStart`, `WPNSprintStop` | [Sprint transitions](#sprint-transitions) | 1st |
| `WPNEquipSprinting`, `WPNEquipFastSprinting` | Sprint transitions with `equip` | 1st |
| `WPNSprintTacticalStart`, `WPNSprintTactical`, `WPNSprintTacticalStop` | [Tactical sprint](#tactical-sprint-and-slide) | 1st |
| `WPNSlide`, `WPNSlideLoop`, `WPNSlideEnd` | [Slide](#tactical-sprint-and-slide) | 1st |
| `WPNInspect`, `WPNInspectEmpty` | [Inspect](#inspect-ammo-check-and-special-attack) | 1st |
| `WPNAmmoCheck`, `WPNAmmoCheckEmpty` | [Ammo check](#inspect-ammo-check-and-special-attack) | 1st |
| `WPNSpecialAttack` | [Special attack](#inspect-ammo-check-and-special-attack) | 1st |
| `WPNSwitchWeaponMode` | [Weapon mode switch](#weapon-mode-switch) | 1st, 3rd (with `thirdPerson` and `powerArmor`) |

## Annotations

| Annotation | What it does |
|---|---|
| `MWB_Reload.InsertShell`, `MWB_Reload.RemoveShell`, `MWB_Reload.CallLoop` | [Load or take out one shell, start the next loop](#looped-reload): `InsertShell` and `RemoveShell` in any reload animation, `CallLoop` with `loopedReload` |
| `MWB_WeaponFireAmmo.<ammo editor ID>` | [Fires one shot of that ammo](#fire-another-ammo-mwb_weaponfireammo) |
| `MWB_WeaponLeftFireAmmo.<ammo editor ID>` | [The same shot, from the left hand](#from-the-left-hand-mwb_weaponleftfireammo) |
| `MWB_UseAlchemyItem.<item editor ID>` | [Uses one of that item](#use-an-item-mwb_usealchemyitem) |
| `MWB_CastSpell.<spell editor ID>` | [Casts that spell](#cast-a-spell-mwb_castspell) |
| `MWB_Event.<anything>` | [Reaches your own F4SE plugin](#your-own-annotations-mwb_event) |
| `MWB_SwitchWeaponMode` | [Switches the weapon mode](#weapon-mode-switch), in `WPNSwitchWeaponMode` |
| `MWB_AmmoCheckShow`, `MWB_AmmoCheckHide` | [Show and hide the ammo check display](#ammo-check-display), in `WPNAmmoCheck` / `WPNAmmoCheckEmpty` |

The vanilla annotations keep working as usual (`reloadComplete`, `SoundPlay`, `weaponFire`...), but a reload that loads shell by shell uses `MWB_Reload` instead of `reloadComplete`.

## Player settings

Your players can enable or disable some of these features in MWB's pages of the Dear Modding UI menu (or in
`Data\F4SE\Plugins\MWB.ini` and `MWB_Custom.ini`). When a feature is disabled, your weapon just behaves like in vanilla.

| Option | `MWB.ini` | What it does |
|---|---|---|
| Bullet in the chamber | `[BulletInChamber] bEnabled` | **OFF by default.** On: a reload with rounds left fills the magazine to its capacity plus one. |
| Slide lock | `[SlideLock] bEnabled` | Off: no slide lock. |
| Tactical Sprint: Enabled | `[TacticalSprint] bEnabled` | **OFF by default.** Off: no tactical sprint, and its animations never play. |
| Slide: Enabled | `[Slide] bEnabled` | **OFF by default.** Off: no slide, and its animations never play. |
| Fire charged shot on full charge | `[FusionCharge] bEnabled` | **OFF by default.** On: a weapon with *Hold input to power* fires by itself at full charge (its *Full power seconds*), and letting go before that cancels the charge. The charged animation and the shot are still yours. |
| Hold to fire semi-automatic | `[SemiAutoHold] bEnabled` | **OFF by default.** On: holding the trigger fires a semi-automatic gun again as soon as it would take a new press. Your firing animations and fire rate don't change. |
| Sighted fire jiggle | `[SightedFireJiggle] bEnabled` | Off: no jiggle after a shot fired while aiming (`WPNAfterJiggleFireSingleSightedAdd`, `WPNAfterJiggleFireAutoSightedAdd`). |
| Weapon inertia | `[ViewmodelInertia] bEnabled` | **OFF by default.** Off: weapons don't react to the camera and movement, and `viewmodelInertia` does nothing. |
| Wall proximity | `[WallProximity] bEnabled` | **OFF by default.** Off: weapons don't pull back near walls, and `wallProximity` does nothing. |
| Hit reaction | `[HitReaction] bEnabled` | **OFF by default.** Off: weapons don't react to hits, and `hitReaction` does nothing. |
| Vanilla weapon movement: While turning, While turning and aiming | `[VanillaMovement] fTurning`, `fTurningAiming` | At 0, your `WPNTurn*Add` and `WPNPitch*Add` animations have no effect. From 1 (the default) to 2, they get stronger. |
| Vanilla weapon movement: Shake when you stop, Shake when you crouch | `[VanillaMovement] bStopping`, `bCrouching` | Off: no jiggle after moving, landing, crouching or standing up. |
| Vanilla weapon movement: While jumping | `[VanillaMovement] fJumping` | At 0, your `WPNJump*Add` animations are barely visible, but they still play and their annotations still work. |
| Vanilla weapon movement: Lower the weapon near objects | `[VanillaMovement] bLowerNearObjects` | Off: your weapon isn't lowered when the player gets too close to something. |
| Sway with 3D scopes | `[AimWobble] b3DScopes` | Off (the default): 3D scopes stay steady. On, they sway and hold the breath (Alt / L3) as the game's own scopes do. |
| Detailed log | `[General] bVerboseLog` | On: `MWB.log` shows every step in detail. Turn it on while testing. |

## Troubleshooting

MWB writes everything that it reads, and every problem that it finds, to `MWB.log` (`Documents\My Games\Fallout4\F4SE`). While testing,
enable *Detailed log* in the *Debug* page of Dear Modding UI (or `bVerboseLog=true` in `MWB.ini`) to also log everything that happens in
game: shells and rounds loaded, sprint and ADS transitions, tactical reloads, weapon actions, slide lock, weapon mode switches, the ammo
check display, breath held, arm animations, ammo fired, items used and spells cast.

MWB's pages in Dear Modding UI, category *For mod authors*, show the same in game:
- *Weapon in hand*: what it reads for the equipped weapon: its state right now, which JSON file and entry turn each
  feature on, the keywords that matter and how many animation replacement rules cover it.
- *Animation Replacer*: each rule that covers the weapon, its conditions one by one (`OK` or `NO` right now), which
  file each animation played last, the rules that were skipped and why, and a checkbox to pause the replacements while you
  compare with the original animations.
- *Log*: `MWB.log` live, with search.
- *Show the debug overlay* (top of *Weapon in hand*, or the *Debug overlay* hotkey in Dear Modding UI's hotkey
  manager): a window on screen while you play, with the gun state, the animations playing (and the file the replacer chose),
  the latest animation replacements and the latest animation events with their payload, to check your annotations.

| Problem | Check |
|---|---|
| Nothing changes on my weapon. | Is your entry in `MWB.log`? If the file was skipped, the log says why (line and column). Does the keyword or FormID match the weapon? Is the `plugin` name right? |
| The weapon freezes or snaps to a strange pose when the new animation should play. | The animation is missing from the weapon's animation folder, or its file name doesn't match the one in [Animations](#animations). |
| Nothing happens at all, even with a correct entry. | Another mod's behavior files may be replacing MWB's, or the weapon has a behavior of its own. Let MWB win the file conflict. |
| `MWB.Inspect()` (or another action) returns `False`. | The weapon needs the key in its entry, the player must be in first person, and the action must be able to start right now (inspect and ammo check only from the hip idle). |
| A looped reload breaks after the first shell. | `WPNReloadCropped.hkx` is missing from the weapon's animation folder. |
| Aiming in or out snaps to a quick broken pose. | With `aimDownSight` on, both `WPNAimDownSightIn.hkx` and `WPNAimDownSightOut.hkx` must be in the weapon's animation folder. With `bVerboseLog=true`, the log says which animation played without an animation. |
| Aiming during a reload shows a broken pose. | A matching sighted animation is missing (see [Sighted reload](#sighted-reload)). |
| The slide lock doesn't move anything. | Check the bone names: with `bVerboseLog=true`, the log lists the weapon's bones and the ones your entry found. |
| The weapon mode hotkey does nothing. | The log says why a switch was refused, and which condition of `when` didn't pass. |
| The weapon shows a broken pose when it switches mode. | `WPNSwitchWeaponMode.hkx` is missing from the folder of that camera. Add it, or set its key in `animation` to `false` (see [How the animation works](#how-the-animation-works)). |
| `"fireModeSwitch" no longer exists` in the log. | It was replaced by the [weapon mode switch](#weapon-mode-switch). The rest of the entry still counts. |
| The weapon switches to automatic but shows a broken pose when firing. | The automatic firing animations are missing (see [Weapon mode switch](#weapon-mode-switch)). |
| An annotation does nothing. | Check the editor ID in the log (unknown IDs are reported). |
| The ammo check display points at the HUD's ammo counter instead of the magazine. | The weapon has no node named like its `bone` (default `WeaponMagazine`), or the node is off the screen while the animation plays. Set `bone` to a node of your weapon's model or skeleton that the animation shows. With `bVerboseLog=true`, the log says which name it looked for and where it was. |
| The `bones` of a mode don't move. | Check the bone names, as for the slide lock: with `bVerboseLog=true`, the log lists the weapon's bones and the ones your entry found. |
| My revolver (or another weapon without a chamber) gets an extra round on reloads. | Give it an [exclusion](#exclusions) with `bulletInChamber`. |
| A weapon has a feature it shouldn't. | An [exclusion](#exclusions) takes it away, whatever entry turns it on. |
| An animation replacement doesn't play. | Is the rule in `MWB.log` (`Animation replacements: N rule(s)`, and a warning for a bad rule)? Is `replace` the name of the file the weapon really plays? Is the file under the right `Animations` folder for the person you are testing? With `bVerboseLog=true`, the log says which file each animation played. The *Animation Replacer* page shows which condition fails. |
| My 3D scope doesn't sway, or the breath key does nothing. | Check the scope mod's keywords (see [3D scopes](#3d-scopes)). `MWB.log` says, for each weapon drawn, whether it has a vanilla scope, a 3D scope or no scope. The player may also have turned *Sway with 3D scopes* off in Dear Modding UI. |
