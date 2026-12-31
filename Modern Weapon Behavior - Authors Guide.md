# Modern Weapon Behavior: guide for weapon authors

This guide shows how to give your weapons the features of Modern Weapon Behavior (MWB): looped reloads, sprint
transitions, sighted reloads, aim in and aim out clips, tactical reloads, inspect and ammo check, slide lock, fire
mode switch, and more.

Most features are turned on per weapon with a small `.json` file that your mod ships. The rest are animation
annotations or IDLE records that work with any animation. Players never edit anything.

Modern Weapon Behavior also has features that work on every weapon by themselves. This guide only covers them where
your weapon may need something from you.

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
  - [Fire mode switch](#fire-mode-switch)
  - [Shots: overpenetration, ricochet and instant hit](#shots-overpenetration-ricochet-and-instant-hit)
  - [Quick reload](#quick-reload)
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
  - [Events for the weapon's behavior: `MWB.NotifyWeaponGraph`](#events-for-the-weapons-behavior-mwbnotifyweapongraph)
- **Reference**
  - [Clips](#clips)
  - [Annotations](#annotations)
  - [Player settings](#player-settings)
  - [Troubleshooting](#troubleshooting)

---

## Quick start

1. **Make the clips** for the features you want (for example `WPNReloadCropped.hkx` for a looped reload) and put
   them in your weapon's animation folder, next to its other clips. See [Clips](#clips).
2. **Write a `.json` file** named after your mod (for example `MyWeapons.json`) that lists your weapon and turns the
   features on:

   ```json
   {
       "entries": [
           { "plugin": "MyWeapons.esp", "keyword": "AnimsMyShotgun", "loopedReload": true, "inspect": true }
       ]
   }
   ```

3. **Ship it** in `Data\F4SE\Plugins\MWB\`, next to this guide.
4. **Recommended: generate your weapon's AnimTextData** with Modern Weapon Behavior installed (see
   [Before you start](#before-you-start)).
5. **Test.** `MWB.log` lists every entry it read and any problem with it (see [Troubleshooting](#troubleshooting)).

---

## Before you start

**Your weapon must use the vanilla gun behavior.** The features live in Modern Weapon Behavior's version of the
vanilla gun behavior (`GunBehavior.hkx` in first person, `WeaponBehavior.hkx` in third person). A weapon whose
animations use these, as nearly every gun does, gets them. A weapon with a behavior file of its own does not.

**AnimTextData is recommended, not required.** Modern Weapon Behavior loads a clip from this guide even when it's
missing from your weapon's AnimTextData (`Meshes\AnimTextData\`), so a new clip works as soon as the file is in the
weapon's animation folder. Generating the AnimTextData is still recommended: it's how the game expects weapon
animations to ship. When you add one of the clips in this guide, generate it again in the Creation Kit, **with Modern
Weapon Behavior installed and active**, so the Creation Kit sees its behaviors and your new clips:

1. **Delete your mod's current `Meshes\AnimTextData` folder.** The Creation Kit doesn't regenerate AnimTextData that
   already exists for the plugin.
2. Generate it again from the command line:

   ```
   CreationKit.exe -GenerateAnimInfo:"MyWeapons.esp" <Data folder> <output folder> --speed --stance
   ```

3. Ship the new `Meshes\AnimTextData` folder from the output folder with your mod.

Don't use `--forceAll` instead of deleting the folder: it also regenerates the AnimTextData of every master plugin,
thousands of files your mod shouldn't ship.

**Let players know.** List Modern Weapon Behavior as a requirement (or an optional one) on your mod page. Its
behavior files must win over other mods that replace the same files.

---

## The JSON file

A file lists weapons under `"entries"`. Each entry names a weapon, a keyword shared by several weapons, or a form
list holding weapons and keywords, and turns on the features it uses:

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
            "fireModeSwitch": true,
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
| `fireModeSwitch` | No | [Fire mode switch](#fire-mode-switch) |
| `aimDownSight` | No | [Aim in and aim out](#aim-in-and-aim-out) |
| `slide` | No | [Tactical sprint and slide](#tactical-sprint-and-slide) |
| `fireLast` | No | [Last shot](#last-shot) |
| `overpenetration`, `ricochet`, `instantHit` | No | [Shots](#shots-overpenetration-ricochet-and-instant-hit) |
| `quickReload` | No | [Quick reload](#quick-reload) |
| `animationReplacements` | No | [Animation replacer](#animation-replacer) (a list of rules, not `true`/`false`) |

**Turning a feature on:** `true` turns it on with its default options. An object (`{ "delay": 0.25 }`) turns it on
and changes only the options it lists. `{}` is the same as `true`. `false`, or leaving the key out, keeps it off.

### Rules

- **FormIDs** start with `0x`. They work with or without the load order prefix, and with light (ESL) plugins.
- **Comments** `//` and `/* */` are allowed.
- **Errors are reported in `MWB.log`.**
  - A file that is not valid JSON, or has an unknown key (a typo such as `"dealy"`), is skipped whole. The log gives
    the line and column.
  - An entry with a bad value (a keyword or weapon that doesn't exist) is skipped alone.
  - A bad option (a negative delay, a slide lock without bones) skips only that feature.
- **Several entries for the same weapon:** an entry naming the weapon wins over keyword entries. A weapon inside a
  form list counts as named, right after the entries that name it directly; a keyword inside a form list counts as a
  keyword entry, after the ones written directly. Among keyword entries, the first one read wins (files are read in
  alphabetical order). This lets one keyword entry cover a family of weapons
  and a weapon entry change one of them. The tactical reload is the only exception (see its section).
- **Name your file after your mod**, so it never replaces another mod's file.

### Form lists

A `formList` entry gives its features to every weapon in the list and to every weapon with a keyword in the list, so a
family of weapons can be kept in one FLST instead of one entry each.

- Only weapons (WEAP) and keywords (KYWD) count. Anything else in the list is ignored, and a form list inside the list
  is not opened.
- The list is read when Modern Weapon Behavior checks a weapon (when it is equipped), not only at startup, so forms
  your scripts add with `FormList.AddForm` count too, from the next time the weapon is equipped.
- `MWB.log` says, at startup, how many weapons and keywords the list holds and how many other items it ignores.
- Exclusions take `formList` too.

---

## Exclusions

An exclusion takes features away from a weapon, whatever turns them on: another mod's `.json` entry, a keyword
entry, or a feature that is on for every gun (such as [Bullet in the chamber](#bullet-in-the-chamber)). Exclusions go
in their own folder, `Data\F4SE\Plugins\MWB\Exclusions\`, one file per mod:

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
  `tacticalReload`, `inspect`, `ammoCheck`, `specialAttack`, `slideLock`, `fireModeSwitch`, `aimDownSight`, `slide`, `fireLast`,
  `overpenetration`, `ricochet`, `instantHit`, `quickReload`),
  `bulletInChamber`, `dropUnspentAmmo` (the player option that drops the rounds left in the magazine on the ground when
  reloading) and `manualReload` (the player option that stops the automatic reload on an empty magazine: an excluded
  weapon still reloads on its own).
- An exclusion always wins, whatever the order of the files. An unknown name in `exclude` is reported in the log and
  ignored; the rest of the entry still counts.
- Modern Weapon Behavior ships `Exclusions\Fallout4.json` (the installer's recommended *Default exclusions* option),
  which takes the round in the chamber away from the vanilla and DLC revolvers, the Double-Barrel Shotgun and the
  weapons without a chamber (Flamer, Minigun, Broadsider, Cryolator, Junk Jet, Thirst Zapper). **Revolvers from your mod need an exclusion of
  their own**: the game cannot tell a revolver apart.

---

## Looped reload

*First and third person.* The weapon reloads one shell per pass and loops until the magazine is full, as in
Fallout 76 and Starfield.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyShotgun", "loopedReload": true }
```

| Option | Default | Description |
|---|---|---|
| `delay` | `0` | Extra seconds to wait before the next pass. Usually not needed. Keep it short: it must end before the `reloadEnd` of `WPNReloadCropped`. |

**How the clips work**

- `WPNReload` plays the start of the reload and the first pass. `WPNReloadCropped` plays every following pass. Both
  end the reload when the magazine is full.
- MWB's annotations run the loop, in `WPNReload` and in `WPNReloadCropped`:

  | Annotation | What it does |
  |---|---|
  | `MWB_Reload.InsertShell` | Loads one shell. A clip can have more than one (a first shell through the ejection port, a pass that loads two or four). Works in any weapon's reload, looped or not. |
  | `MWB_Reload.CallLoop` | Starts the next pass (`WPNReloadCropped`) here, if the magazine still needs more than the rest of this clip loads. Put it after the pass's last `InsertShell`, where the next pass should blend in. Only with `loopedReload` on; ignored otherwise. |
  | `MWB_Reload.RemoveShell` | Takes one round out of the magazine and puts it back in your ammo (the opposite of `InsertShell`); with an empty magazine it does nothing. For example, a round pulled from the chamber before the reload. Works in any clip, looped or not; a later `InsertShell` can load it back. |

- **No `reloadComplete` in these clips:** `reloadComplete` is the game's, and fills the whole magazine at once.
- A pass with several `InsertShell` that needs fewer shells skips ahead: once the magazine is full, the clip jumps
  to its last `InsertShell` and plays its ending from there. For example, a pass that loads four shells when only
  two are missing plays the first two, then the last one's moment and the ending. Make the clip look the same at
  every `InsertShell` (the hand at the loading port) so the jump doesn't show.
- NPCs follow the same annotations: `InsertShell` loads one shell and `CallLoop` starts the next pass, as for the
  player.
- **Without the loop:** `InsertShell` also works in a weapon without `loopedReload` (or with it excluded), in its
  `WPNReload`. A revolver whose reload has six `InsertShell`, one per chamber, loads only the missing rounds and
  skips ahead to the last one, the same way. The clip has no `reloadComplete`; a clip with fewer `InsertShell` than
  missing rounds leaves the magazine short.
- Pressing fire or reload during the loop stops it at the end of the current pass. Aiming can only cut the last pass
  short.

**The weapon needs**

- `WPNReloadCropped.hkx` next to `WPNReload.hkx`, in the first person animation folder and in the third person one.
- With a [tactical reload](#tactical-reload): `WPNReloadReserveCropped.hkx` too.

> **Updating from MWB 2.3 or older:** the loop used to load one shell on each `reloadComplete`. Rename every
> `reloadComplete` of the looped clips to `MWB_Reload.InsertShell`, and add `MWB_Reload.CallLoop` right after the
> last one of each clip (the same time is fine). Without that, the weapon fills its magazine in one pass, with no loop.

> The installer's optional *Lever Action fix* adds the loop to Far Harbor's lever action rifle. Its `DLCCoast.json`
> is a working example.

---

## Sprint transitions

*First person.* The weapon plays a start clip before the sprint loop and a stop clip after it:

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
| `equip` | **`false`** | Drawing the weapon while sprinting plays `WPNEquipSprinting` (or `WPNEquipFastSprinting`) instead of `WPNEquip` (`WPNEquipFast`), then goes straight into `WPNSprint`. If the sprint stops midway, the clip is cut and `WPNSprintStop` plays (when `stop` is on), or the weapon goes back to the idle or run. |

**How the clips work**

- No annotations needed. Each clip blends in over 0.1 s and into the next one over its last 0.1 s.
- No footstep sounds needed either: MWB plays the sprint's footsteps under `WPNSprintStart`, and the walking footsteps
  under `WPNSprintStop` when the player keeps walking.
- `WPNSprintStart` should end in the pose `WPNSprint` starts in. It can ramp the sprint field of view up (the Z
  translation of the `Camera Control` bone).
- `WPNSprintStop` should start in the sprint pose and end in the idle pose, with the field of view back to normal.
  Firing, aiming and reloading cut it short.
- `WPNEquipSprinting` / `WPNEquipFastSprinting` work like `WPNEquip`: the weapon is ready 0.5 s before the clip ends.
- **Jumping while sprinting** plays them too: the jump plays `WPNSprintStop` into the idle pose while in the air, and
  the landing plays `WPNSprintStart` back into `WPNSprint` (each only when it is on).

**The weapon needs**

- `WPNSprintStart.hkx` and/or `WPNSprintStop.hkx` next to `WPNSprint.hkx` (and the equip clips, with `equip`).

---

## Tactical sprint and slide

*Tactical sprint: first and third person. Slide: first person.* Two player options (off by default, Dear Modding UI page
*Movement*, sections *Tactical Sprint* and *Slide*), as in Call of Duty: pressing sprint again while sprinting turns
on a faster **tactical sprint** (pressing it once more goes back to the normal sprint), and crouching while sprinting
**slides**. Both work with every weapon, without any clip. A jump keeps the tactical sprint on. In third person the
tactical sprint plays the normal sprint faster. In first person your weapon can add its own clips:

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle",
  "sprintTransitions": { "tacticalStart": true, "tactical": true, "tacticalStop": true },
  "slide": true }
```

```
sprint -> WPNSprintTacticalStart -> WPNSprintTactical -> WPNSprintTacticalStop -> idle or run
sprint -> WPNSlide -> idle
```

| Key | Default | Description |
|---|---|---|
| `tacticalStart` (in `sprintTransitions`) | `false` | Play `WPNSprintTacticalStart` when the tactical sprint begins, and again when the sprint comes back during it (after firing with *Fire while sprinting*, for instance). |
| `tactical` (in `sprintTransitions`) | `false` | Play `WPNSprintTactical` as the tactical sprint's loop. Without it the tactical sprint loops `WPNSprint`, played faster. |
| `tacticalStop` (in `sprintTransitions`) | `false` | Play `WPNSprintTacticalStop` when the tactical sprint stops. Without it, `WPNSprintStop` (if `stop` is on). |
| `slide` | `false` | Play `WPNSlide` during the slide. Without it, the slide begins with the weapon's sprint stop clip (`WPNSprintTacticalStop` or `WPNSprintStop`), if it has one. |

**How the clips work**

- No annotations needed. Each clip blends in over 0.1 s and into the next one over its last 0.1 s. `WPNSprintTactical`
  loops; the others play once. The three tactical clips play at the sprint's speed. As with the sprint transitions,
  MWB plays the footsteps: the tactical sprint's under `WPNSprintTacticalStart`, the walking ones under
  `WPNSprintTacticalStop`.
- `WPNSprintTacticalStart` should start in the sprint pose (it also begins straight from idle or run when the sprint
  comes back as a tactical one) and end in the pose `WPNSprintTactical` starts in; `WPNSprintTacticalStop` should end
  in the idle pose, with the field of view back to normal, like `WPNSprintStop`.
- Jumping during the tactical sprint plays `WPNSprintTacticalStop` (or `WPNSprintStop`) while in the air and, on
  landing, `WPNSprintTacticalStart` (or straight into `WPNSprintTactical`), as with the
  [sprint transitions](#sprint-transitions).
- `WPNSlide` starts in the sprint pose and ends in the idle pose. It plays once, to its end, however long the
  slide lasts (0.75 s by default, a player setting, 0.1 to 2 s): about 1 s is fine, and a longer slide goes on in the
  idle pose. Standing up, firing, aiming and reloading (allowed after the first 0.05 s) cut it short.

**The weapon needs**

- `WPNSprintTacticalStart.hkx`, `WPNSprintTactical.hkx`, `WPNSprintTacticalStop.hkx` and/or `WPNSlide.hkx`, next to
  `WPNSprint.hkx`, for the keys you turn on.

---

## Sighted reload

*First person.* The player can aim during the reload. Aiming blends the reload into a sighted version of the same
clip, at the same point, and letting go blends back. The view zooms in as when aiming, and a looped reload keeps
looping. While aiming, firing waits for the reload to end, and the reload ends in the aimed pose.

No options: turn it on with `true`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "sightedReload": true }
```

**The weapon needs** these clips, next to `WPNReload.hkx`:

| Clip | Sighted version of | Needed |
|---|---|---|
| `WPNReloadSighted.hkx` | `WPNReload` | Always |
| `WPNReloadSightedCropped.hkx` | `WPNReloadCropped` | With a looped reload |
| `WPNReloadReserveSighted.hkx` | `WPNReloadReserve` | With a tactical reload |
| `WPNReloadReserveSightedCropped.hkx` | `WPNReloadReserveCropped` | With both |

- Each sighted clip must be **as long as** the clip it mirrors and have the **same annotations at the same times**
  (`reloadComplete`, sounds...).
- A reload that ends in the sights cuts straight to the sighted idle, with no blend, so the next shot plays in full:
  end each sighted clip on the pose of `WPNIdleSighted`.
- If a matching sighted clip is missing, aiming during that reload shows a broken pose.

---

## Aim in and aim out

*First person.* Going into the sights and out of them plays two clips of the weapon, instead of the vanilla
crossfade between the hip pose and the sighted pose:

```
idle or walk -> WPNAimDownSightIn -> sighted idle ... -> WPNAimDownSightOut -> idle or walk
```

No options: turn it on with `true`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "aimDownSight": true }
```

**How the clips work**

- **Make both clips.** With `aimDownSight` on, both clips play: aiming in plays `WPNAimDownSightIn` and aiming out
  plays `WPNAimDownSightOut`. If one of them is missing from the weapon's animation folder, that move snaps to a quick
  broken pose. Give the weapon both, or leave the key off.
- **They always last the weapon's aim transition.** Each clip is sped up or slowed down to last exactly the sighted
  transition time of the weapon in the player's hands (`fSightedTransitionSeconds`, with its mods), the same time the
  view takes to zoom in. A 15-frame clip (0.5 s) on a weapon with a 0.25 s transition plays at twice its speed, so it
  is never cut short. Animate at whatever length is comfortable: the timing comes from the weapon.
- `WPNAimDownSightIn` should start in the hip idle pose and end in the sighted idle pose; `WPNAimDownSightOut` the
  other way around. No annotations needed. Each clip blends in over 0.1 s and into the next pose over 0.1 s at its
  end.
- Firing during `WPNAimDownSightIn` fires from the sights, as during the vanilla transition. Aiming again, reloading,
  throwing a grenade or bashing during `WPNAimDownSightOut` cut it short.
- Aiming in or out during automatic fire, a bolt charge or a charge-up keeps the vanilla crossfade. Aiming during a
  [sighted reload](#sighted-reload) switches the reload clip, as before.

**The weapon needs** `WPNAimDownSightIn.hkx` and `WPNAimDownSightOut.hkx`, next to its other first person clips.

---

## Last shot

*First person; third person optional. Single shot.* The shot that fires the last round in the magazine plays a clip
of its own instead of the weapon's usual fire clip: `WPNFireLastReady` from the hip, `WPNFireLastSighted` from the
sights; in third person, `WPNFireLastReadySlave`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyPistol", "fireLast": true },
{ "plugin": "MyWeapons.esp", "weapon": "0x000804", "fireLast": { "sighted": false } }
```

| Option | Default | Description |
|---|---|---|
| `ready` | `true` | Play `WPNFireLastReady` for the last shot from the hip. Off: the usual `WPNFireSingleReady`. |
| `sighted` | `true` | Play `WPNFireLastSighted` for the last shot from the sights. Off: the usual `WPNFireSingleSighted`. |
| `firstPerson` | `true` | Play the first person clips (`ready`, `sighted`). |
| `thirdPerson` | `false` | Play `WPNFireLastReadySlave` for the last shot in third person, from the hip and from the sights. |

**How the clips work**

- Each clip takes the place of the usual fire clip and works the same way: give it the same annotations as your
  `WPNFireSingleReady` / `WPNFireSingleSighted` (sounds and the rest). The end works as in the usual clip: firing again
  is possible from 0.5 s before its end, and it hands over to the idle 0.33 s (from the sights, 0.4 s) before its end.
- A good place for the slide or bolt locking back on an empty magazine. The [slide lock](#slide-lock) locks during the
  clip; with `disableInFireLast`, it waits for the clip to end.
- **Third person:** the weapon's own fire animation is `WPNFireSingleReadySlave`, the same from the hip and from the
  sights (the body's fire clips are shared by every weapon of the grip). `WPNFireLastReadySlave` takes its place on the
  last shot: make it like your `WPNFireSingleReadySlave`.
- Automatic fire keeps its usual clips, also for the last round.
- **Turn on only the clips the weapon has.** A clip that is on but missing from the weapon's animation folder shows a
  broken pose on the last shot.

**The weapon needs** `WPNFireLastReady.hkx` and/or `WPNFireLastSighted.hkx`, next to `WPNFireSingleReady.hkx`; with
`thirdPerson`, `WPNFireLastReadySlave.hkx` next to each `WPNFireSingleReadySlave.hkx` of the weapon (the `Player`
folder too, if it has one).

---

## Tactical reload

*First person; third person optional.* When the weapon reloads with rounds still in the magazine, it plays
`WPNReloadReserve` instead of `WPNReload`.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "tacticalReload": true },
{ "plugin": "MyWeapons.esp", "weapon": "0x000804", "tacticalReload": { "thirdPerson": true } }
```

| Option | Default | Description |
|---|---|---|
| `firstPerson` | `true` | Use it in first person. |
| `thirdPerson` | `false` | Use it in third person. Turn it on only if the weapon has a third person `WPNReloadReserve` too. |

Unlike the other features, **every** keyword entry that matches a weapon counts: first or third person is on if any of
them turns it on. An entry naming the weapon itself still wins over all of them.

**Weapons made for the Tactical Reload mod work as they are.** The `TacticalReload.json` installed with Modern Weapon
Behavior turns the tactical reload on for its keywords (`AnimsReloadReserve` in first person, `AnimsReloadReserve3rd`
in third person). The tactical reload itself is Modern Weapon Behavior's. Tactical Reload's extra animations (jammed
reload, fire mode switch, dry fire, last round, empty equip) don't play; those actions play the normal
animations.

**The weapon needs**

- `WPNReloadReserve.hkx` next to `WPNReload.hkx` (also in the third person folder, with `thirdPerson`).
- With a looped reload: `WPNReloadReserveCropped.hkx`. With a sighted reload: the Reserve sighted clips (see
  [Sighted reload](#sighted-reload)).

> Not tested yet on big guns and shoulder mounted weapons.

---

## Inspect, ammo check and special attack

*First person.* Three clips your mod plays when it wants to: from a hotkey, a holotape, a menu button, a quest
script... Modern Weapon Behavior adds the `MWB` Papyrus script for them (`Scripts\MWB.pex`). To compile your own
scripts against it, add `Scripts\Source\User\MWB.psc` to your compiler's import path.

| Function | Plays | JSON key |
|---|---|---|
| `MWB.Inspect()` | `WPNInspect` | `inspect` |
| `MWB.AmmoCheck()` | `WPNAmmoCheck` | `ammoCheck` |
| `MWB.SpecialAttack()` | `WPNSpecialAttack` | `specialAttack` |

Each function only works for weapons whose entry turns its key on. It returns `True` if the clip started, and `False`
if it can't start right now or the weapon in hand has no entry for it.

**First person only.** In third person every one of them is refused and returns `False`; the camera doesn't change.
Plan your script for it (for example, check `False` and do nothing, or tell the player).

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
| `empty` | both | `false` | With an empty magazine, play `WPNInspectEmpty` / `WPNAmmoCheckEmpty` instead: the slide locked back, the bolt open, an empty magazine... With a round in the magazine, the normal clip plays. |
| `bone` | `ammoCheck` | `"WeaponMagazine"` | Where the [ammo check display](#ammo-check-display) points: a bone of the first person skeleton or any node of the weapon's model. |

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "inspect": { "empty": true }, "ammoCheck": { "empty": true, "bone": "WeaponBolt" } }
```

**Hotkeys:** players can bind keys to *Inspect weapon* and *Check ammo* in Dear Modding UI's hotkey manager. They
work with every weapon that has `inspect` / `ammoCheck` in its entry, so your mod doesn't need hotkeys of its own for
them. The special attack has no hotkey: calling it is up to your mod.

**Inspect and ammo check**

- Start only from the hip idle: weapon out, not aiming, nothing else going on.
- Anything the player does (fire, reload, aim, melee, sprint) cuts them short.
- Footsteps keep playing while walking, and the weapon blends back to the idle when the clip ends.

**Melee weapons** can have the inspect too: the same `inspect` key, the same hotkey and `MWB.Inspect()`, playing the
weapon's `WPNInspect.hkx` from the melee idle. Attacking, blocking, jumping and sprinting cut it short. Melee weapons
have no `empty` inspect, no ammo check and no special attack.

**Special attack** plays like an attack:

- It can't start while firing, reloading or in melee, until the playing clip allows a new action (its `initiateStart`
  annotation). It can start from a sprint, like melee.
- Fire, reload and aim can only cut it short after an `initiateStart` annotation in the clip; without one, it plays to
  the end. An `AttackEnd` annotation ends it early.
- `weaponFire` fires the weapon. `weaponSwing` followed by `hitFrame` strikes, as in `WPNMelee`.
- **Tip:** a `weaponFire` placed after `weaponSwing`/`hitFrame` does nothing, unless an `attackState.Enter` annotation
  comes between them. Or simply put `weaponFire` first.
- To fire a different ammo during the attack, use [`MWB_WeaponFireAmmo`](#fire-another-ammo-mwb_weaponfireammo)
  rather than the Papyrus `Weapon.Fire()`.

**The weapon needs** the clips for the keys it turns on: `WPNInspect.hkx`, `WPNAmmoCheck.hkx`, `WPNSpecialAttack.hkx`,
plus `WPNInspectEmpty.hkx` / `WPNAmmoCheckEmpty.hkx` with `"empty": true`.

### Ammo check display

While `WPNAmmoCheck` (or `WPNAmmoCheckEmpty`) plays, the HUD shows how full the magazine is, next to a magazine icon,
pointing at the weapon's magazine and following it as the animation moves it:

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
- By default it shows for the whole clip. To choose the moments, put an `MWB_AmmoCheckShow` annotation where it should
  appear (for example, when the magazine comes into view) and an `MWB_AmmoCheckHide` where it should fade out. Without
  `MWB_AmmoCheckShow`, it shows from the start of the clip.
- The HUD's ammo counter lights up along with it.

---

## Slide lock

*First and third person, player only.* While the magazine is empty, bones of the weapon move and turn by the amounts
you give: the slide or bolt held back, as a real gun locks open on its last round. They go back as soon as a round is
loaded. No new clips needed.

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

`"slideLock": true` is not enough: it needs at least one bone.

| Option | Default | Description |
|---|---|---|
| `bones` | (required) | The bones to move. See below. |
| `disableInEmptyReloads` | `false` | `true`: the bones go back while a reload that started empty plays, and the `hideBones`/`showBones` nodes return to normal, so the reload shows the weapon exactly as you animated it (a magazine you hide while locked shows again for the reload). `false`: they stay as locked until the reload loads a round. |
| `disableInFireLast` | `false` | `true`: the slide locks (bones, lock sound and hidden nodes) only after the last shot clip (`WPNFireLastReady`, `WPNFireLastSighted`, `WPNFireLastReadySlave`) ends, for a last shot animation that already locks the slide. `false`: it locks as the last round is fired, while the clip plays. |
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

- The values are added on top of the animation. The last shot's fire animation already moves the slide back, so for a
  moment it moves back twice as far. A short `blendIn`, about as long as the slide's recoil, hides that.
- With [last shot](#last-shot) clips (`fireLast`), the slide locks while the clip plays. If the clip already animates
  the slide locked back, use `disableInFireLast`: the slide lock takes over at the clip's end (`blendIn` smooths the
  hand-over).
- To find the bone names, turn on *Detailed log* (`bVerboseLog=true` in `MWB.ini`): `MWB.log` lists the weapon's bones when it is drawn,
  and says which ones your entry found.

---

## Fire mode switch

*First person.* The player switches the weapon between automatic and semi-automatic with a hotkey. The weapon plays
`WPNSwitchFireMode`, and the switch happens during it. The choice stays with that weapon in the player's saves.

No options needed: `true` turns it on.

```json
{ "plugin": "MyWeapons.esp", "keyword": "AnimsMyRifle", "fireModeSwitch": true }
```

**Option: a pose for each mode.** Bones of the weapon can hold a different position and rotation in each mode, on
top of every animation, in first and third person: the selector lever, for example. They follow the switch as it
happens, and every weapon shows the pose of its current mode when drawn.

```json
{
    "plugin": "MyWeapons.esp",
    "keyword": "AnimsMyRifle",
    "fireModeSwitch": {
        "autoBones": [ { "name": "WeaponExtra1", "pitch": -5 } ],
        "singleBones": [ { "name": "WeaponExtra1", "pitch": 5 } ],
        "blend": 0.1
    }
}
```

| Option | Default | Description |
|---|---|---|
| `autoBones` | none | The bones to move while the weapon is automatic. Each bone takes the same keys as in [Slide lock](#slide-lock) (`name`, `x`, `y`, `z`, `pitch`, `roll`, `yaw`). |
| `singleBones` | none | The same, while the weapon is semi-automatic. |
| `blend` | `0` | Seconds to move from one pose to the other after a switch (0: at once, at the `MWB_SwitchFireMode` annotation). |

A bone listed in only one of the two stays as animated in the other mode. The values add up with the
[slide lock](#slide-lock)'s if both list the same bone.

**Hotkey:** players bind a key to *Switch fire mode* in Dear Modding UI's hotkey manager. Your mod can also call
`MWB.SwitchFireMode()` (see [Inspect, ammo check and special attack](#inspect-ammo-check-and-special-attack) for the
script). It returns `True` if the clip started. In third person the switch is refused (the hotkey does nothing, and
the function returns `False`).

**How the clip works**

- Put an `MWB_SwitchFireMode` annotation where the switch should happen (for example, when the thumb flips the
  selector). Without the annotation, the weapon switches when the clip ends.
- It plays like the inspect: only from the hip idle, footsteps keep playing while walking, and it blends back to the
  idle when it ends.
- If the player fires, aims, reloads, melees or sprints before the switch, the clip is cut short and the weapon
  **doesn't** switch.

**What switches**

- Automatic or semi-automatic fire, from the next shot.
- The fire sound: automatic weapons in Fallout 4 pick their looping fire sound with the `s_30_Auto` sound keyword,
  which the switch adds or removes. A weapon whose automatic sound depends on another keyword keeps the sound of the
  mode it was built with.
- The perks: the `WeaponTypeAutomatic` keyword is added or removed, so Commando applies in automatic, and Gunslinger
  and Rifleman in semi-automatic.
- In automatic, the weapon fires at its rate of fire. Check that it makes sense for a weapon built as semi-automatic.

**The weapon needs**

- `WPNSwitchFireMode.hkx`, next to the weapon's other clips.
- The fire clips of both modes: `WPNFireSingleReady` and `WPNFireSingleSighted` (and their variants) for
  semi-automatic, and `WPNFireAutoReadyForward`, `WPNFireAutoReadyBack` and `WPNFireAutoSighted` for automatic, with
  their `WPNAfterJiggle*` additives. A pistol usually has only the first set.
- `Modern Weapon Behavior.esp` active (it comes with Modern Weapon Behavior).

**Not switched:** weapons that charge their shots (such as the Gauss rifle), and a weapon while the player carries
two or more identical copies of it in a single stack.

---

## Shots: overpenetration, ricochet and instant hit

*Player and NPCs, first and third person.* What a shot does when it lands. No animation needed. The keyword can come
from the weapon or from an OMOD, so a barrel or a magazine can give any of them to the weapon:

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

- They work together: a weapon can have the three.
- They work with bullets (hitscan projectiles) and with projectiles of the **Missile** and **Arrow** types. Grenades,
  flames and continuous beams are left out, and so are projectiles with an explosion (for overpenetration, only the
  Missile and Arrow ones) and projectiles of spells.
- An Arrow projectile that goes through several targets leaves its model only where the shot ends.
- In V.A.T.S., shots don't bounce, an `instantHit` projectile flies as usual, and a Missile or Arrow doesn't go through
  its target.

---

## Quick reload

*Player only, first and third person.* The emptier the magazine, the faster the reload: the usual time with a full
magazine, 80% of it with an empty one, in between for the rest. The speed is set when the reload starts. No
animation needed.

```json
{ "plugin": "MyWeapons.esp", "keyword": "MyLightMagazine", "quickReload": true }
```

---

## Animation replacer

*First and third person, in and out of Power Armor; the player only.* Plays another animation file in place of one of the weapon's clips when
conditions pass: a reload that changes each time, an idle with variations, a fire clip for the last rounds of the
magazine. Nothing changes in your plugin, your subgraph or your `AnimTextData`: the replacement files are loaded by
Modern Weapon Behavior, and they can come from any folder, yours or another weapon's.

`animationReplacements` is a list of rules in the weapon's entry. Each rule reads as a sentence: *replace* this clip
*with* this file *when* these conditions pass.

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
| `replace` | required | The clip to replace, by the name of the animation file it plays, without folder or extension (`"WPNReload"`, `"WPNIdleReady"`). Upper and lower case don't matter. |
| `with` | required | The animation to play instead, relative to `Meshes`. A list plays variants: each item is a path, or `{ "file": "...", "weight": 2 }` to make it come up more often (whole numbers, 1 or more). |
| `variantOrder` | `"random"` | With a list in `with`: `"random"` picks by weight each time the clip plays; `"sequential"` plays them one after the other, in a cycle (weights are ignored). |
| `pickAgainEachLoop` | `false` | For looping clips (idles): pick again on every loop, not only when the clip starts. |
| `recheckWhilePlaying` | `false` | Check the conditions while the clip plays, and switch in the middle when another rule (or none: the weapon's own clip) should play. |
| `blendSeconds` | see text | Seconds to blend from the old pose to the new one when the clip switches (0 to 5). Default `0.25` for a switch in the middle and `0` (a cut) for `pickAgainEachLoop`. |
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
| `ammoTypes` | A list of ammo. The weapon must have one of them loaded. |
| `fireMode` | `"automatic"` or `"semiAutomatic"`. Follows the weapon's mods. |
| `isAiming` | `true` while aiming down the sights (also firing from them), `false` from the hip. |
| `isSprinting`, `isTacticalSprinting`, `isSliding`, `isSneaking`, `isMoving`, `isJumping`, `isSwimming`, `isInCombat` | `true` or `false`: the player must be (or not be) in that state. `isTacticalSprinting` and `isSliding` are the tactical sprint and the slide of Modern Weapon Behavior. `isMoving` is the player pushing the movement keys or stick. |
| `movementDirection` | A list of `"forward"`, `"backward"`, `"left"`, `"right"`. The player must be moving to one of them. A diagonal counts for both sides. |
| `hasPerks` | A list of perks, each a perk or `{ "perk": "...", "minimumRank": 2 }`. The player must have **all** of them (rank 1 or the rank asked, or higher). |
| `hasMagicEffects` | A list of magic effects. **All** of them must be active on the player (chems, food, spells, perk effects). |
| `actorValues` | A list of `{ "actorValue": "ActionPoints", "lessThan": 30 }`, with the same comparisons. The actor value goes by editor ID (`"Health"`, `"ActionPoints"`, `"Agility"`...). The current value counts, buffs and damage included. |
| `graphVariables` | A list of variables of the player's behavior graph, each `{ "name": "...", "type": "bool", "isTrue": true }` or `{ "name": "...", "type": "int" or "float", "greaterThan": 0.5 }` with the same comparisons. A variable the graph doesn't have fails. |
| `matchesConditionsOf` | A list of idles (IDLE), perks (PERK) or magic effects (MGEF). The conditions you gave them in the Creation Kit must pass on the player, **all** of them. Use it for anything the keys here don't have. |
| `chance` | A percentage, more than 0 and up to 100. The rule only counts that often, rolled when the clip starts (and on each loop with `pickAgainEachLoop`). |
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

Reads: sneaking, **and** half a magazine or less **or** under Jet, **and** not in combat.

**`actorGraph`**

```json
"actorGraph": {
    "player": { "firstPerson": true, "thirdPerson": false },
    "powerArmor": { "firstPerson": true, "thirdPerson": false }
}
```

- `player` is the player out of Power Armor, `powerArmor` the player in it. Each takes `true` (both persons) or
  `{ "firstPerson", "thirdPerson" }`.
- NPCs always play their own clips: replacements are for the player only.
- With `actorGraph`, only what it turns on counts: anything left out is off.
- It filters the files of the rule by their folder: with `"player": { "firstPerson": true }`, only the files under
  `_1stPerson` play, and only for the player.

**Which rule plays**

- The entry decides the weapons, as for every feature: rules of entries naming the weapon come first, then form lists
  with the weapon, keyword entries, form lists with a keyword, and [global rules](#global-rules) last. Inside each,
  the order of the files and of the list.
- The first rule whose conditions pass **and** that has a file for the graph the clip plays in wins. If none does, the
  weapon's own clip plays.
- A `"sequential"` rule keeps one cycle for everyone who uses it. Two rules (first and third person, or an empty and a
  tactical reload) keep two cycles.

<a id="global-rules"></a>**Global rules: any weapon, or none**

An entry without `keyword`, `weapon` or `formList` holds global rules: they count with any weapon in hand and with
none, so they can replace clips every weapon shares (a third person run, an idle) or the ones the player plays
unarmed. `plugin` is optional here too: with it, the entry waits for that plugin to be loaded.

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
- They are tried after every rule tied to the weapon, so a weapon's own rule for the same clip wins when it passes.
- A global rule replaces that clip in every graph that plays it, for every weapon. Narrow it with `actorGraph` and with
  `hasKeywords` / `doesNotHaveKeywords` on the weapon.
- With no weapon in hand, the weapon conditions (`hasKeywords` on the weapon, the ammo and magazine conditions,
  `ammoTypes`, `fireMode`) never pass, and `doesNotHaveKeywords` on the weapon always passes.
- Clips started by idles (IDLE records) are not replaced.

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

- Some states blend two clips: the first person automatic fire from the hip is `WPNFireAutoReadyBack` and
  `WPNFireAutoReadyForward`, not `WPNFireAutoReady`. Replace the ones the weapon really plays.
- A replacement starts from its beginning, also when it switches in the middle of a clip.
- With `recheckWhilePlaying`, the conditions are checked again while the clip plays, but `chance` is not rolled
  again: the pick made when the clip started stays.
- The replacement should end like the clip it replaces (same last pose, the same annotations the behavior waits for,
  such as `reloadComplete`), or the next clip starts from a jump.
- A bad rule (no `replace` or `with`, a path outside `Animations`, a form that doesn't exist, a comparison that can
  never be true, an `actorGraph` with no file in the graphs it turns on) is skipped alone, and `MWB.log` says why. `MWB.log` also says how many rules were read and, with `bVerboseLog=true`, which file each clip played.
- **Older versions of Modern Weapon Behavior don't know `animationReplacements` and skip the whole file.** Put your
  rules in a file of their own (for example `MyWeapons - Animations.json`), so a player with an older version only
  misses the replacements.
- Rules can't be turned off by an [exclusion](#exclusions).

---

## Bullet in the chamber

*First and third person, every gun, no JSON; off by default.* A reload that starts with rounds left in the magazine fills it to its
capacity plus one: the round left in the chamber (30 becomes 31). A reload from empty fills it to the capacity, as in
vanilla. A full magazine without the extra round can still be reloaded to get it.

It applies to the player's guns with a magazine, except:

- weapons with a [looped reload](#looped-reload) (one shell at a time);
- weapons that hold a single round;
- weapons whose ammo is a charged item (fusion cores);
- weapons in [Exclusions](#exclusions). **Give your revolvers, and any weapon without a chamber, an exclusion.**

---

## 3D scopes

*First person, every gun, no JSON.* A 3D scope is one the player looks through without the game's scope view, such as
See Through Scopes'. Modern Weapon Behavior gives it what the game's scopes have: the sights sway while aiming, and the
breath key (Alt / L3) steadies them. **Off by default:** the player turns it on with *Sway with 3D scopes*
(`[AimWobble] b3DScopes`).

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

*First and third person, every gun with a bolt charge (the weapon's *Bolt Action* flag), no JSON.* After each shot the
bolt charge (`WPNBoltChargeReady`/`Sighted`) starts when the fire clip reaches its bolt point, a fixed time **before
the end of the fire clip**. So the length of your fire clip sets when the pump or bolt starts: make each one
**as long as the shot itself plus the time below**, holding the last frame for the extra part.

| Person | Clip | Bolt point (before the clip's end) |
|---|---|---|
| 1st | `WPNFireSingleReady` | 0.5 s |
| 1st | `WPNFireSingleSighted` | 0.532 s |
| 3rd | `WPNFireSingleReady` | 0.6 s |
| 3rd | `SneakWPNFireSingleReady` | 0.333 s |
| 3rd | `WPNFireSingleSighted` | 0.369 s |
| 3rd, Power Armor | `WPNFireSingleReady` | 0.6 s |

- In third person these are the **body** fire clips, in the weapon's third person folder (the `Player` one, and the
  Power Armor one), not `WPNFireSingleReadySlave`. The easiest way is the vanilla body clip with its last frame held
  longer. Keep its `weaponFire` annotation (frame 0 or 1).
- Keep the bolt point close after the weapon's *Attack Delay*: the player can fire again from the Attack Delay on,
  and a shot before the bolt point skips the bolt charge (as in vanilla first person).
- Without these clips the vanilla ones play: in third person the bolt charge starts about 0.07 s after the shot.
- In vanilla, third person ignores the bolt point and starts the bolt charge on the shot itself; Modern Weapon
  Behavior makes it wait, as first person does.

---

## Arm animations

*First person.* An animation that takes over **one arm only**, on top of whatever the weapon is doing. The weapon
stays in the player's hands with its own animation, and the arm blends back to it at the end. For example, the left
hand leaves the weapon to use a phone, then grabs the weapon again. Works with guns and melee weapons.

Not set in the JSON file, and not tied to any weapon. The animation is a plain `.hkx` from any folder (no
AnimTextData needed), played with `PlayIdle` on an IDLE record:

| IDLE field | Value |
|---|---|
| Behavior Graph | `Actors\Character\_1stPerson\Behaviors\RootBehavior.hkx` (Power Armor: `Actors\PowerArmor\_1stPerson\Behaviors\PowerArmorFirstRoot.hkx`, in a separate IDLE) |
| Animation Event | one of the events below |
| Animation File | your `.hkx`, relative to `Meshes\` (e.g. `Actors\Character\_1stPerson\Animations\MyMod\UsePhone.hkx`) |
| Parent | none needed |

**The Creation Kit doesn't list these events.** Modern Weapon Behavior adds its event names to the game's behaviors
while the game loads them, so they work in game, but the Creation Kit only lists the events written in the behavior
files. Create the IDLE in the Creation Kit with any event, then set its **`ENAM - Animation Event`** to one of the
events below in FO4Edit (for example `dyn_MWB_LeftArmLocked`). If you open and save that IDLE in the Creation Kit
again, check the event in FO4Edit afterwards: the Creation Kit may replace one it doesn't know.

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

- One per arm: a left arm animation and a right arm animation can play together. On the same arm, a new animation
  without `Locked` cuts one without `Locked` that is playing (or blending back) and starts over, as picking things up
  quickly does. If either one is `Locked`, the one playing goes on to its end and the new one is refused: the IDLE
  does not play (`PlayIdle` returns `False` once the IDLE is refused).
- They always start, whatever the weapon is doing: firing, reloading, a grenade throw. The Locked ones hold back what
  the weapon would start **after** them (a burst already held goes on until the trigger is released); the others hold
  back nothing, so the player can, for example, use something with the left hand and keep firing with the right.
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
- The blend in and out take 0.1 s each; the blend out starts 0.1 s before the end.
- Annotations work as in any animation: `SoundPlay.<sound>`, and `AnimObjLoad.<ANIO>` / `AnimObjDraw.<ANIO>` for a prop
  in the hand. Give the ANIO record the unload event `AnimObjUnequip`, as the vanilla ones have, so the prop is removed
  when the arm returns to the weapon (with both arms playing, when the second one returns).

---

## Fire another ammo: `MWB_WeaponFireAmmo`

An annotation that fires one shot of any ammo, named by its editor ID:

```
MWB_WeaponFireAmmo.MyAmmoEditorID
```

Whoever plays the animation fires it, the player or an NPC. Not set in the JSON file. The shot:

- comes out of the weapon's muzzle, with its muzzle flash, mods and projectile count;
- always uses the ammo's own projectile, even if the weapon has a projectile override;
- does **not** play the weapon's fire sound (add a `SoundPlay` annotation for yours), does **not** use a round from the
  magazine, and never triggers a reload;
- gives no recoil: the aim does not kick and the spread does not grow;
- fires once per annotation, at any point of the clip. Add several to fire several shots.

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

The same shot, but it starts at the character's `WeaponLeft` bone instead of the weapon's muzzle, and goes where the
weapon aims. With a weapon out, its muzzle flash plays at the left hand for that shot; with fists or no weapon out
there is no flash. Both annotations can be used in the same clip.

---

## Use an item: `MWB_UseAlchemyItem`

The vanilla stimpak animation applies the stimpak at its `UseStimpak` annotation: the healing starts, and the stimpak
leaves the inventory, at that moment. `MWB_UseAlchemyItem` does the same for **any** alchemy item (chems, food, drinks,
your own items), named by its editor ID:

```
MWB_UseAlchemyItem.MyItemEditorID
```

Whoever plays the animation, the player or an NPC, uses one of that item from their own inventory. Not set in the JSON
file.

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

Like `MWB_UseAlchemyItem`, for a spell (SPEL): whoever plays the animation, the player or an NPC, casts the spell at the
annotation, named by its editor ID:

```
MWB_CastSpell.MySpellEditorID
```

Nothing else is needed: no JSON, keyword, IDLE or inventory item. Any animation can carry it (an IDLE's, a weapon's, a
reload...).

The spell is cast like the Papyrus `Spell.Cast(character)`:

- at once, from the character, at full strength;
- with no target: a **Self** spell affects the character, an **Aimed** spell fires its projectile forward, and a
  **Target Actor** spell finds no target;
- abilities, addictions and diseases can't be cast this way (the log says so): use the Papyrus `AddSpell` for those.

**Notes**

- The editor ID is not case sensitive. An unknown one is written to the log and casts nothing.
- One spell per annotation; to cast two, use two annotations.
- Works in the same places as `MWB_UseAlchemyItem`, and a weapon with its own behavior also casts when the animation
  ends. An animation cut short before the annotation casts nothing.

---

## Your own annotations: `MWB_Event`

*For mods with their own F4SE plugin.* Any annotation that starts with `MWB_Event.` reaches your plugin, from every
behavior Modern Weapon Behavior ships (guns, melee, fists, no weapon out, first and third person, Power Armor). Name the
rest as you like:

```
MWB_Event.MyMod_ThrowKnife
```

Modern Weapon Behavior does nothing with it. Your plugin receives it as a `BSAnimationGraphEvent` on the actor, like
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

Moves up to that many rounds from what the player carries into the magazine of the gun in hand, even past its
capacity. It never makes ammo: with no rounds left to move, it does nothing.

---

## Events for the weapon's behavior: `MWB.NotifyWeaponGraph`

```papyrus
MWB.NotifyWeaponGraph("MyGlowOn")
```

Sends an animation event to the behavior of the weapon in the player's hands (the one of its model, such as the
vanilla `RevolverFX`), so a script can start a sequence or a glow on the weapon.

---

## Clips

Every clip a weapon can add, by feature. Put them next to the weapon's other clips (and, recommended,
[generate its AnimTextData](#before-you-start) again).

| Clip | Feature | Person |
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
| `WPNSlide` | [Slide](#tactical-sprint-and-slide) | 1st |
| `WPNInspect`, `WPNInspectEmpty` | [Inspect](#inspect-ammo-check-and-special-attack) | 1st |
| `WPNAmmoCheck`, `WPNAmmoCheckEmpty` | [Ammo check](#inspect-ammo-check-and-special-attack) | 1st |
| `WPNSpecialAttack` | [Special attack](#inspect-ammo-check-and-special-attack) | 1st |
| `WPNSwitchFireMode` | [Fire mode switch](#fire-mode-switch) | 1st |

## Annotations

| Annotation | What it does |
|---|---|
| `MWB_Reload.InsertShell`, `MWB_Reload.RemoveShell`, `MWB_Reload.CallLoop` | [Load or take out one shell, start the next pass](#looped-reload): `InsertShell` and `RemoveShell` in any reload clip, `CallLoop` with `loopedReload` |
| `MWB_WeaponFireAmmo.<ammo editor ID>` | [Fires one shot of that ammo](#fire-another-ammo-mwb_weaponfireammo) |
| `MWB_WeaponLeftFireAmmo.<ammo editor ID>` | [The same shot, from the left hand](#from-the-left-hand-mwb_weaponleftfireammo) |
| `MWB_UseAlchemyItem.<item editor ID>` | [Uses one of that item](#use-an-item-mwb_usealchemyitem) |
| `MWB_CastSpell.<spell editor ID>` | [Casts that spell](#cast-a-spell-mwb_castspell) |
| `MWB_Event.<anything>` | [Reaches your own F4SE plugin](#your-own-annotations-mwb_event) |
| `MWB_SwitchFireMode` | [Switches the fire mode](#fire-mode-switch), in `WPNSwitchFireMode` |
| `MWB_AmmoCheckShow`, `MWB_AmmoCheckHide` | [Show and hide the ammo check display](#ammo-check-display), in `WPNAmmoCheck` / `WPNAmmoCheckEmpty` |

The vanilla annotations keep working as usual (`reloadComplete`, `SoundPlay`, `weaponFire`...); a reload that loads
shell by shell uses `MWB_Reload` instead of `reloadComplete`.

## Player settings

Players can turn off some of the features your weapon uses, on Modern Weapon Behavior's pages in the Dear Modding UI menu
(or in `Data\F4SE\Plugins\MWB.ini` and `MWB_Custom.ini`). When a feature is off, your weapon simply behaves the vanilla
way for it.

| Option | `MWB.ini` | What it does |
|---|---|---|
| Bullet in the chamber | `[BulletInChamber] bEnabled` | **Off by default.** On: a reload with rounds left fills the magazine to its capacity plus one. |
| Slide lock | `[SlideLock] bEnabled` | Off: no slide lock. |
| Fire mode switch | `[FireModeSwitch] bEnabled` | Off: no fire mode switch, and loading a save takes switched weapons back to their own mode. Applies after restarting the game. |
| Tactical Sprint: Enabled | `[TacticalSprint] bEnabled` | **Off by default.** Off: no tactical sprint, and its clips never play. |
| Slide: Enabled | `[Slide] bEnabled` | **Off by default.** Off: no slide, and `WPNSlide` never plays. |
| Fire charged shot on full charge | `[FusionCharge] bEnabled` | **Off by default.** On: a weapon with *Hold input to power* fires by itself at full charge (its *Full power seconds*), and letting go before that cancels the charge; the charged clip and the shot are yours as usual. |
| Hold to fire semi-automatic | `[SemiAutoHold] bEnabled` | **Off by default.** On: holding the trigger fires a semi-automatic gun again as soon as it would take a new press; your fire clips and fire rate don't change. |
| Sighted fire jiggle | `[SightedFireJiggle] bEnabled` | Off: no jiggle after a shot fired while aiming (`WPNAfterJiggleFireSingleSightedAdd`, `WPNAfterJiggleFireAutoSightedAdd`). |
| Sway with 3D scopes | `[AimWobble] b3DScopes` | Off (the default): 3D scopes stay steady. On, they sway and hold the breath (Alt / L3) as the game's own scopes do. |
| Detailed log | `[General] bVerboseLog` | On: `MWB.log` shows every step in detail. Turn it on while testing. |

## Troubleshooting

Everything Modern Weapon Behavior reads, and every problem it finds, is written to `MWB.log`
(`Documents\My Games\Fallout4\F4SE`). Turn on *Detailed log* in Dear Modding UI, page *Debug* (`bVerboseLog=true` in `MWB.ini`) while testing for every detail: each
shell loaded, each round chambered, each sprint transition, aim in and aim out clip, tactical reload, weapon action, slide lock, fire mode
switch, ammo check display, breath held, arm animation, ammo fired, item used and spell cast.

Modern Weapon Behavior's pages in Dear Modding UI, category *For mod authors*, show the same in game:
- *Weapon in hand*: what it reads for the equipped weapon: its state right now, which JSON file and entry turn each
  feature on, the keywords that matter and how many animation replacement rules cover it.
- *Animation Replacer*: each rule that covers the weapon, its conditions one by one (`OK` or `NO` right now), which
  file each clip played last, the rules that were skipped and why, and a checkbox to pause the replacements while you
  compare with the original animations.
- *Log*: `MWB.log` live, with search.
- *Show the debug overlay* (top of *Weapon in hand*, or the *Debug overlay* hotkey in Dear Modding UI's hotkey
  manager): a window on screen while you play, with the gun state, the clips playing (and the file the replacer chose),
  the latest animation replacements and the latest animation events with their payload, to check your annotations.

| Problem | Check |
|---|---|
| Nothing changes on my weapon. | Is your entry in `MWB.log`? If the file was skipped, the log says why (line and column). Does the keyword or FormID match the weapon? Is the `plugin` name right? |
| The weapon freezes or snaps to a strange pose when the new clip should play. | The clip is missing from the weapon's animation folder, or its file name doesn't match the one in [Clips](#clips). |
| Nothing happens at all, even with a correct entry. | Another mod's behavior files may be replacing Modern Weapon Behavior's, or the weapon has a behavior of its own. Let Modern Weapon Behavior win the file conflict. |
| `MWB.Inspect()` (or another action) returns `False`. | The weapon needs the key in its entry, the player must be in first person, and the action must be able to start right now (inspect and ammo check only from the hip idle). |
| A looped reload breaks after the first shell. | `WPNReloadCropped.hkx` is missing from the weapon's animation folder. |
| Aiming in or out snaps to a quick broken pose. | With `aimDownSight` on, both `WPNAimDownSightIn.hkx` and `WPNAimDownSightOut.hkx` must be in the weapon's animation folder. With `bVerboseLog=true`, the log says which clip played without an animation. |
| Aiming during a reload shows a broken pose. | A matching sighted clip is missing (see [Sighted reload](#sighted-reload)). |
| The slide lock doesn't move anything. | Check the bone names: with `bVerboseLog=true`, the log lists the weapon's bones and the ones your entry found. |
| The fire mode hotkey does nothing. | The player must be in first person, the weapon needs `fireModeSwitch` in its entry, and `Modern Weapon Behavior.esp` must be active. The log says why a switch was refused. |
| The weapon switches to automatic but shows a broken pose when firing. | The automatic fire clips are missing (see [Fire mode switch](#fire-mode-switch)). |
| An annotation does nothing. | Check the editor ID in the log (unknown IDs are reported). |
| The ammo check display points at the HUD's ammo counter instead of the magazine. | The weapon has no node named like its `bone` (default `WeaponMagazine`), or the node is off the screen while the clip plays. Set `bone` to a node of your weapon's model or skeleton that the animation shows; with `bVerboseLog=true`, the log says which name it looked for and where it was. |
| A fire mode pose doesn't move anything. | Check the bone names, as for the slide lock: with `bVerboseLog=true`, the log lists the weapon's bones and the ones your entry found. `Modern Weapon Behavior.esp` must be active, and *Fire mode switch* on. |
| My revolver (or another weapon without a chamber) gets an extra round on reloads. | Give it an [exclusion](#exclusions) with `bulletInChamber`. |
| A weapon has a feature it shouldn't. | An [exclusion](#exclusions) takes it away, whatever entry turns it on. |
| An animation replacement doesn't play. | Is the rule in `MWB.log` (`Animation replacements: N rule(s)`, and a warning for a bad rule)? Is `replace` the name of the file the weapon really plays? Is the file under the right `Animations` folder for the person you are testing? With `bVerboseLog=true`, the log says which file each clip played. The *Animation Replacer* page shows which condition fails. |
| My 3D scope doesn't sway, or the breath key does nothing. | Check the scope mod's keywords (see [3D scopes](#3d-scopes)). `MWB.log` says, for each weapon drawn, whether it has a vanilla scope, a 3D scope or no scope. The player may also have turned *Sway with 3D scopes* off in Dear Modding UI. |
