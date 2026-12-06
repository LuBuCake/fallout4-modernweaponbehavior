/*
    This file is part of Modern Weapon Behavior.
    Modern Weapon Behavior is free software: you can redistribute it
    and/or modify it under the terms of the GNU General Public License
    as published by the Free Software Foundation, either version 3 of
    the License, or (at your option) any later version.
    Modern Weapon Behavior is distributed in the hope that it will
    be useful, but WITHOUT ANY WARRANTY; without even the implied
    warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
    See the GNU General Public License for more details.
    You should have received a copy of the GNU General Public License
    along with Modern Weapon Behavior. If not, see <https://www.gnu.org/licenses/>.
*/

#pragma once

namespace Panel::ChangelogText
{
    struct Entry
    {
        std::string_view Version;
        std::string_view Change;
    };

    inline constexpr std::array<Entry, 106> Entries{ {
        { "2.9", "The MCM menu was replaced by Dear Modding UI, which is now required. Your old settings are brought over automatically; hotkeys need to be set again." },
        { "2.9", "New menu pages: a list of every feature, an exclusions editor, this changelog, and tools for weapon authors (weapon info, live log and an on-screen debug overlay)." },
        { "2.9", "New Animation Replacer: weapon mods can swap any of their animations for others, picked at random or in order, depending on things like ammo left, aiming, sprinting or perks." },
        { "2.9", "Third person: bolt-action weapons now wait for the shot animation before working the bolt, just like in first person." },
        { "2.9", "For weapon authors: shots fired from an animation (MWB_WeaponFireAmmo) no longer kick, and the new MWB_WeaponLeftFireAmmo fires from the left hand." },
        { "2.9", "Fixed fusion-style charging starting new charges by itself or ending too early." },
        { "2.9", "Slide: going downhill keeps the slide going and speeds it up, the steeper the faster; going uphill ends it, and so does running into a wall. You can also steer it left and right. New settings: Downhill speed, Uphill grace and Steering resistance." },
        { "2.9", "New tactical sprint option, Only tactical sprint drains AP: the normal sprint no longer drains action points (also in power armor), but they come back slower while you sprint (Action points regen while sprinting, 0.33 by default), after the game's usual delay." },
        { "2.9", "Holding your breath while aiming with a 3D scope or without a scope now brings the sights back to the center, smoothly (new setting: Hold breath recenter time), instead of leaving them off center." },
        { "2.9", "For weapon authors: the authors' guide moved next to the ESP, as \"Modern Weapon Behavior - Authors Guide.md\" (it was F4SE\\Plugins\\MWB\\README.md)." },
        { "2.8", "New hotkey to lower and raise your weapon (first person)." },
        { "2.8", "The running animation with the weapon lowered now follows your movement speed." },
        { "2.8", "During a tactical sprint, pressing sprint again goes back to the normal sprint instead of stopping." },
        { "2.8", "The end of a sighted reload now cuts straight to the sighted idle, so the first shot after the reload is no longer swallowed by the blend; authors: end the sighted reload clip in the sighted idle pose." },
        { "2.7", "Slide lock: hidden and shown bones now follow the locked bones, and with disableInEmptyReloads they return to normal during empty reloads, so a new magazine no longer disappears from the hand." },
        { "2.6", "Fixed the sprint FOV showing in third person with the option off, when switching to third person or holstering while sprinting." },
        { "2.6", "New option Fire charged shot on full charge (off by default): weapons that charge fire on their own at full charge, releasing early cancels, holding charges again." },
        { "2.6", "New option Hold to fire semi-automatic (off by default): holding the trigger keeps firing semi-automatic weapons." },
        { "2.6", "New animation annotations MWB_dyn_StartLoop and MWB_dyn_EndLoop loop part of any animation until a Papyrus call ends or releases the loop." },
        { "2.6", "Fixed aiming and other MWB features in Power Armor first person when Tactical Reload is installed." },
        { "2.6", "Fixed the fusion-style charge firing early after releasing right after an automatic shot." },
        { "2.6", "Fixed Hold to fire semi-automatic adding an extra shot to a normal click." },
        { "2.5", "Fixed a crash when loading a save on the old-gen game with See Through Scopes." },
        { "2.5", "Full equip on weapon switch now also works with melee weapons." },
        { "2.5", "New option Fire mode switch on every gun (experimental, off by default): the hotkey switches fire mode instantly on guns without their own fire mode switch, at most once every 0.5 seconds." },
        { "2.4", "Looped reloads now use the MWB_Reload annotations: InsertShell adds one round and CallLoop starts the next pass; the Lever Action fix animations were updated." },
        { "2.4", "InsertShell also works without loopedReload, a pass with extra InsertShell skips to the last one when the magazine is full, and NPCs now do looped reloads too." },
        { "2.4", "Tactical sprint now works in third person, at the same speed as in first person." },
        { "2.4", "Jumping while sprinting plays the sprint transitions and no longer ends the tactical sprint." },
        { "2.4", "See Through Scopes no longer flickers at the start of a sighted bolt charge." },
        { "2.4", "MWB now adds its events and variables to every behavior the game loads, for much better compatibility with other behavior mods; it ships 7 behavior files instead of 38 and no longer includes a Power Armor first-person root." },
        { "2.4", "Authors: set the event of arm animation IDLEs in FO4Edit, since the Creation Kit no longer lists them." },
        { "2.4", "Fixed firing during a tactical sprint dropping back to the normal sprint." },
        { "2.4", "Fixed the tactical reload of Vanilla Reanimation Project." },
        { "2.4", "Sprint start and stop clips now blend out over 0.25 seconds instead of ending abruptly." },
        { "2.3", "Fixed firing during and right after a sighted bolt charge playing the hip fire animation and blending oddly." },
        { "2.3", "Fixed the end of a looped reload being skipped after a quick tap on aim." },
        { "2.3", "Stopping a looped reload by firing no longer cuts its ending." },
        { "2.2", "Arm animations that are not Locked now restart on the same arm instead of being refused, fixing the weapon swinging aside when picking up items quickly." },
        { "2.2", "Manual reload: pulling the trigger on an empty magazine now dry fires instead of reloading." },
        { "2.2", "Default exclusions now cover the vanilla Double-Barrel Shotgun, which was loading 3 shells." },
        { "2.1", "New slide lock key disableInFireLast: the slide now locks as soon as the magazine is empty, or waits for the last-shot clip to finish when set to true." },
        { "2.1", "Fixed aim getting stuck and the sprint getting slow when sprinting in the middle of a sighted bolt charge." },
        { "2.1", "Fixed weapons with their own GunBehavior not firing while aiming after a sighted shot." },
        { "2.0", "A sighted reload started while aiming no longer leaves the sights for a moment, so See Through Scopes no longer flickers." },
        { "2.0", "Sprint start and stop clips now play footsteps." },
        { "2.0", "Jumping during a tactical sprint returns to the normal sprint." },
        { "2.0", "Slide lock waits for the last-shot clip to finish." },
        { "2.0", "Last shot in third person: the weapon's WPNFireLastReadySlave clip, with the new thirdPerson key in fireLast." },
        { "2.0", "Fixed aim getting stuck after loading a save even with the fix from 1.7." },
        { "2.0", "Arm animations reworked: each arm plays its own, only a busy arm refuses a new one, and Locked animations always play; fixes the optional stimpak locking the player in combat." },
        { "2.0", "Sighted bolt charge: toggling aim no longer restarts the bolt or its sound, and the bolt after a shot always plays." },
        { "2.0", "See Through Scopes stays on during sighted reloads and sighted bolt charges." },
        { "2.0", "Fixed the third-person automatic fire rate increasing on state changes (releasing aim while firing, walking, crouching, turning)." },
        { "1.9", "Fixed a crash when sliding with FP Gunplay Overhaul." },
        { "1.8", "New Tactical sprint option (off by default): press sprint again while sprinting for faster movement and animation at a higher AP cost, like in Call of Duty." },
        { "1.8", "New Slide option (off by default): crouch while sprinting to slide forward, with sounds based on the ground material; crouch again to stand up." },
        { "1.8", "Tactical sprint and slide numbers can be tuned; authors can add optional tactical sprint clips and a slide clip per weapon." },
        { "1.8", "Last shot: optional WPNFireLastReady and WPNFireLastSighted clips play on the last round, with the new fireLast key and exclusion." },
        { "1.8", "New in-game exclusions panel: exclude features per weapon or keyword without writing JSON, applied immediately." },
        { "1.8", "MCM reorganized into Reload, Weapons, Movement, Interface, Exclusions, Hotkeys and Debug pages; saved choices are kept." },
        { "1.8", "Ammo check: the icon now matches the weapon type and shows the remaining rounds." },
        { "1.8", "New option Ammo check on every gun (off by default): shows the ammo check widget for 2.5 seconds on weapons without an ammo check animation." },
        { "1.8", "New sub-option for Bullet in the chamber: only on weapons with a first-person tactical reload." },
        { "1.8", "Fixed crashes with the weapon HUD on loading screens and when the ammo check display closes; the widget falls back to the HUD ammo counter when its bone is off screen." },
        { "1.7", "Arm animations now work with melee weapons; Locked ones block attacks and blocking." },
        { "1.7", "Fixed aim being stuck right after loading a save." },
        { "1.6", "New exclusion manualReload for weapons that should reload on their own with Manual reload on." },
        { "1.6", "Slide lock: new lock and release sounds, and bones that can be hidden or shown while locked (such as the rounds in the magazine)." },
        { "1.6", "Weapon HUD: fixed a broken reserve count and shows the name you gave the weapon at the workbench." },
        { "1.6", "New option Full equip on weapon switch (off by default): the full equip animation plays when switching weapons from favorites or hotkeys." },
        { "1.6", "The sighted reload aim lock now resets when switching weapons." },
        { "1.6", "The default exclusions are now a separate, recommended installer option." },
        { "1.5", "Clips missing from AnimTextData now load on their own, so AnimTextData is recommended but no longer required." },
        { "1.5", "Animated aim in and out with the new aimDownSight key, timed to the weapon's aim time." },
        { "1.5", "New option Sighted fire jiggle (on by default)." },
        { "1.5", "Fixed sprinting too fast with Addictol's Sprint Speed Mult." },
        { "1.5", "Hold breath no longer releases when firing with 3D scopes or without a scope." },
        { "1.5", "Fixed sighted fire not being recognized, which affected aim sway, hold breath, fire mode switching and Fire while sprinting." },
        { "1.5", "Hold to block now slows you by 50% instead of 30%." },
        { "1.4", "Third-person tactical reloads now animate the weapon parts." },
        { "1.3", "Form lists can be used in weapon JSON files and exclusions." },
        { "1.3", "Weapon HUD: ammo names without sorting tags and a counter above 999." },
        { "1.3", "Reloading with both legs crippled in third person now goes through the tactical reload choice." },
        { "1.3", "Fixed head tracking for the player and NPCs." },
        { "1.2", "Fixed crashes on the old-gen game when aiming and when loading a save with See Through Scopes, and 8 fake grenades on the HUD." },
        { "1.2", "New options, off by default: Hold to block, Fire while sprinting and Manual reload." },
        { "1.2", "Third-person weapon behavior fixes from another Nexus mod." },
        { "1.1", "MWB is now standalone: its own tactical reload, sprint reload and sprint bolt charge, without Tactical Reload or Sprint Reload, and it translates Tactical Reload's events." },
        { "1.1", "Per-weapon JSON files and exclusions." },
        { "1.1", "New animation annotations to fire ammo, use an item, cast a spell and send events." },
        { "1.1", "Arm animations, with or without camera, plus an optional plugin for a stimpak on the left arm." },
        { "1.1", "Weapon actions: inspect and ammo check hotkeys, empty inspect and empty ammo check, and ammo check text attached to a bone in 11 languages; first-person-only actions are refused in third person." },
        { "1.1", "Slide lock, fire mode switching (adds the required Modern Weapon Behavior.esp) and a pose per fire mode." },
        { "1.1", "New options Bullet in the chamber and Drop unspent ammo (off by default)." },
        { "1.1", "New weapon HUD." },
        { "1.1", "Sprint: equip while sprinting, reload to idle, optional sprint FOV in third person and sprint animation speed." },
        { "1.1", "Aim sway and hold breath for See Through Scopes sights, three Aim sway options, and a fix for See Through Scopes sights slowly drifting." },
        { "1.1", "Fixed the bolt charge being cut when switching perspective." },
        { "1.0", "Looped reloads in first and third person." },
        { "1.0", "Sprint start and stop, and equip while sprinting, in first person." },
        { "1.0", "Sighted reloads in first person." },
        { "1.0", "Tactical reload set in JSON, without keywords." },
        { "1.0", "Inspect, ammo check and special attack through Papyrus." },
        { "1.0", "Merged behaviors combining vanilla, Tactical Reload, Sprint Reload and See Through Scopes." },
        { "1.0", "Installer option for the Far Harbor Lever Action fix." },
    } };
}
