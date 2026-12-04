# Need for Speed Underground 2 for the PS Vita

A fan project that enables you to play your own PC copy of Need For Speed Underground 2 (Version 1.2) on your PS VITA. This is not the game files for Need For Speed Underground 2. You must provide your own legally obtained copy of the game. This project provides a compatibility layer along with performance optimisations to allow the PC version of the game to run on a PS VITA system.

This is not a decompilation or rewrite of the game. The game's own code is translated to C++ ahead of time from your copy of SPEED2.EXE, and the gameplay itself (physics, AI, career, saves) is left as it is.

Changes fall into two groups. Compatibility changes replace what the Vita does not have: Windows, Direct3D 9, mouse and keyboard etc. Performance changes make the game run faster on the Vita's hardware, and some of them deliberately change how things are drawn, for example simpler scenery models at a distance. Anything that visibly changes the picture is a setting that can be turned on/off in config.

It is very possible that some of these changes have brought about unexpected bugs/crashes that do not exist in the PC version, and this is something that will constantly be addressed with updates.

[Features](#feature-reference) · [Install](#install) · [Controls](#controls) · [Settings](#settings) · [Online](#online-and-lan-play) · [Career](#career) · [Changelog](#changelog-by-test-build) · [Report Bug](../../issues)

> **Playtest.** The game is playable in all aspects. The entire career mode is working, and the framerate is good in most scenes.
> Expect rough edges.

## What this fork adds

This fork builds on [danos-x5/NFSUG2_VITA](https://github.com/danos-x5/NFSUG2_VITA) (up to v0.9.4, with its
language setting, headlights, Extra Options rows, stick settings and NFSU2 Unlimiter) and brings the PS Vita most of
what [nfsu2.xyz](https://nfsu2.xyz) (NFSU2 Revived, the browser version) has. The [Feature reference](#feature-reference)
below lists every feature with how to use it and its setting; the sections after it go into detail.

- **Online play on the NFSU2 Revived server** ([nfsu2.xyz](https://nfsu2.xyz)): the game's Online and LAN menus
  reach the players of the browser version, and `online_server=` in the settings file picks a community server for
  the `direct` mode. See [Online and LAN play](#online-and-lan-play).
- **Free roam with other players**, NFSU2 Revived's free-roam mod built in: names, flags and license plates on
  players' cars, **quick chat** with sixteen phrases in four groups, typed messages to friends, a chat log on the left,
  crews, friends, the same weather for everyone, and the phone's **Friends, Nearby and Races** pages. See
  [Free roam with other players](#free-roam-with-other-players) and [The phone](#the-phone-friends-nearby-races-and-tracks).
- **Races with other players from free roam:** drive up to a race spot and open a lobby or join one, with a lobby
  panel on the left and the game's own rings on the ground at race spots. The Vita can host too, with the PC game's
  `server.dll` and `server.cfg`. See [Races with other players](#races-with-other-players).
- **NFSU2 Revived's free-roam extras:** player messages, outruns and drift battles with other players, drift mode
  with the drift event's own score box and an angle meter, horns other players hear, their car sounds, show-off (hood,
  trunk and doors) and blocked players. See [Free roam extras](#free-roam-extras).
- **nfsu2.xyz's career changes:** 10 garage slots and **Trade Car**, **Save** in the pause menu, unique parts after
  Caleb, **Race again**, and **Tracks** (free roam on the race tracks' own maps). See [Career](#career).
- **nfsu2.xyz's map and HUD mods:** the career's hidden races on the map, the distance to your GPS destination, and the
  Bank and top-left box shown only when they have something to say. See [Map and HUD](#map-and-hud).
- **Car looks:** Stance (camber, offset, tire width, front and rear ride height), Wing off and Hood off per car in
  Customize's Body Shop, your own license plate, and the Corolla's factory stickers off. See
  [Stance, Hood off and car looks](#stance-hood-off-and-car-looks).
- **Vinyls and mod packs:** the game's hidden vinyl category, Art Factory 28 to 34 from nfsu2.xyz's vinyl packs, and
  nfsu2.xyz's `MODPACKS` (such as the open construction tunnel). See [Vinyls](#vinyls) and [Mod packs](#mod-packs).
- **Vita Settings**, an icon in the game's own menus with the browser version's settings, made of the game's own
  option screens, including **cloud saves** on nfsu2.xyz. See [Vita Settings](#vita-settings).
- **Controls in the game's own Options > Controls:** Horn, Drift Mode and Quick Chat rows in Customize, bound by
  pressing the button, Hold or Press for the game's own actions, and a Press and a Hold action sharing one button.
  See [Controls](#controls).
- **Crash and freeze reports** in `crashes/`, and the last run's log kept. See [Crash reports](#crash-reports).
- **Quality of life:** digital steering, a right stick camera, free look that eases back, fast travel from the World
  Map and skipping the intro movies. See [Quality of life options](#quality-of-life-options).
- **Its own app and data folder:** title ID `NFSU2REVD`, game files in `ux0:data/NFSU2REVD/`, so it sits beside
  danos' port without sharing saves or settings. See [Moving from the old folder](#moving-from-the-old-folder).
- Faster loading of other players' cars in free roam (car builds spread over frames, the parts database indexed,
  simpler models sooner), and a stand-in car for another player's car whose files your game folder does not have (such
  as the EU cars).

## Feature reference

One line per feature: where to find it, how to use it, and the setting that switches it. "cfg" is
`NeedForSpeedUnderground2.cfg` and "ini" is `scripts/NFSU2FreeRoam.ini`, both in `ux0:data/NFSU2REVD/`; Vita Settings
edits both (see [Settings](#settings)). **Tested** says how far it has been played on a real Vita: *yes* (played and
working), *light* (played a little, may have rough edges) or *no* (in a test build, not yet confirmed on hardware).

### Features: online and free roam

| Feature | How to use it | Setting | Tested |
|---------|---------------|---------|--------|
| NFSU2 Revived server | The game's Online and LAN menus; free roam with others needs it | cfg `network=revived` (default) | yes |
| Your claimed name | Vita Settings > Multiplayer: Player name and Passphrase (Cross opens the keyboard) | cfg `revived_name`, `revived_passphrase` | yes |
| Free roam with others | Copy the ini into `scripts/`, or Vita Settings > Mods > Free roam On | ini `Enable` | yes |
| Names, flags | Over other players' cars; pick your flag in Vita Settings > Free Roam | ini `Names`, `Flag`, `ShowFlags` | yes |
| Worlds (rooms) | Only players in the same world meet; Vita Settings > Free Roam > World | ini `Room` | no |
| Crews | Crew-mates' names and map arrows in the crew colour | ini `Crew`, `CrewColours` | light |
| Quick chat (16 phrases) | Triangle, a direction for a group, the same direction again for its phrase; Circle goes back | ini `QuickChat`, `QuickChatPhrases`, `QuickChatGroups`; cfg `quick_chat_button`, `quick_chat_mode` | no |
| Typed messages | In quick chat press Select: the Vita keyboard, to friends only | (always on with quick chat) | yes |
| Chat log | Left of the screen: quick chat near you, friends' messages (gold) | (always on) | yes |
| Add friend | Nose to nose with a player, quick chat, Add friend; or Vita Settings > Social > Add friend by name | Vita Settings > Social | light |
| Blocked players | You and they never see each other | ini `Blocked` | light |
| Same weather | Everyone in free roam has the same rain, from the clock | (always on in free roam with others) | no |
| Car meets | nfsu2.xyz's parked-car meets, as the PC plugin has them | (built in) | no |
| Phone: Friends, Nearby, Races | The game's SMS screen, pages before Inbox; Cross joins, Triangle invites or hosts, Square for More | (with free roam with others) | no |
| Phone: friends' messages | In the SMS screen's Inbox after the game's own; Cross replies, Square deletes | (with free roam with others) | no |

### Features: races with other players

| Feature | How to use it | Setting | Tested |
|---------|---------------|---------|--------|
| Open a lobby | D-pad Up at a race spot (a career race's card asks Solo or Multiplayer) | ini `Races` | yes |
| Join a lobby | Hold D-pad Left at the race spot, or Cross on the phone's Races page from anywhere | ini `Races` | yes |
| Start / Friends only | Hosting: D-pad Up starts once a second player is in; hold D-pad Down for Friends only | | light |
| Hosting | Needs `server.dll` and `server.cfg` (patch 1.2) next to `SPEED2.EXE` | | light (a second hosted race in one session is unconfirmed) |
| Race rings | The race type's ring on the ground where a career marker is gone | ini `RaceRings` | yes |
| Call a trip off | Hold Start + Select for 2 seconds if the LAN menus stop answering | | light |

### Features: free roam extras

| Feature | How to use it | Setting | Tested |
|---------|---------------|---------|--------|
| Player messages | A line at the top when a player joins, leaves or opens a race nearby | (always on) | yes |
| Outruns with players | Stay close; Engage when the outrun icon shows | (always on) | light |
| Drift mode | Hold D-pad Right: score box under the Bank, with Best, multiplier, Total and the drift angle | cfg `drift_button`, `drift_button_mode` | light |
| Drift battle | Drift mode on, then Engage another player's outrun | | light |
| Horn | Red button on the right edge, or a bound button; nine sounds | ini `Horn`; cfg `horn_button`, `horn_touch_button` | light |
| Other players' car sounds | Their engines, nitrous and hydraulics | ini `CarSounds` | light |
| Show-off | Select + L with the car standing: hood, trunk, doors, all, closed | (always on) | light |

### Features: career

| Feature | How to use it | Setting | Tested |
|---------|---------------|---------|--------|
| 10 garage slots | The career's car select has slots 6 to 10, two opening per stage | (always on) | yes |
| Trade Car | Garage car select, Square: sells the car for 80 % of what you spent on it | (always on) | no |
| Save in the pause menu | Career free roam's pause menu, Save after Return to Explore Mode | (always on) | light |
| Unique parts after Caleb | Once Caleb is beaten every career car's shops have the unique parts | (always on) | no |
| Race again | Won races of finished stages come back on the map, a few at a time, and pay again | ini `RaceAgain`, `RaceAgainCount` (Vita Settings > Career) | no |
| Tracks | Phone, Tracks page: Cross loads free roam on a race track's own map, or back to the city | (always on in career free roam) | no |
| Fast travel | World Map, pick a place, Accept, then **No** to the GPS question | cfg `fast_travel` | yes |

### Features: map and HUD

| Feature | How to use it | Setting | Tested |
|---------|---------------|---------|--------|
| Hidden races | The career's 33 hidden races on the map like the others | ini `HiddenRaces` (Vita Settings > Mods) | no |
| GPS distance | Distance to the GPS destination under its arrow | ini `GpsDistance` (Vita Settings > Mods) | no |
| Bank and top-left box | Shown only after money changes, or when there is a message or marker | (always on) | no |
| Chat log position | Starts lower, clear of the D-pad's arrow | (always on) | no |

### Features: car looks, vinyls and mods

| Feature | How to use it | Setting | Tested |
|---------|---------------|---------|--------|
| Stance | Customize > Body Shop > Stance (after Rims): camber, offset, tire width | ini `Stance`; per car in the profile's `MODPARTS.DAT` | light |
| Front and rear ride height | Same page; the body tilts when they differ | per car | no |
| Wing off | Same page: takes the spoiler off | per car | no |
| Hood off | Same page: the engine shows | per car | light |
| License plate | Same page, last row: up to 8 letters and digits on every car | ini `Plate` | no |
| Corolla stickers off | Same page, only while you drive a Corolla | ini `CorollaStickers` | no |
| Hidden vinyl category | Vinyl shop, after Sponsor, for cars that have any | (always on) | no |
| Art Factory 28 to 34 | Vinyl shop, after Art Factory 27, once vinyl packs are in `VINYLPACKS/` | (on when the packs are there) | no |
| Mod packs (tunnel) | `MODPACKS/<mod>/...`, for example the open construction tunnel in free roam | (on when the pack is there) | no |
| EU cars | Corsa and 106 in the US game, or as a stand-in for other players' EU cars | Extra Options `UnlockRegionalCars` | light |

### Not on the Vita yet

nfsu2.xyz features with no public code to port, or that need the browser: turn signals and hazards, GPS signals, crash
damage and headlights seen by other players, 20 slots after Caleb, UG1 vinyls, HQ vinyls, open parking lots, travel
points to UG1 tracks and other cities, and trips to a friend from the Tracks page.

## Requirements

- Need for Speed Underground 2 for PC, installed (your own copy). The whole game folder is needed, about 1.7 GB.
- The port is only compatible the US Version 1.2 `SPEED2.EXE`, the one with SHA-256
  `f9dd86c054878ce6276beb07c1fd61874f7a1e4bf1f241b084c65b73e24168a7`. See [Mods](#mods).
- PS Vita with HENkaku / Ensō and [VitaShell](https://github.com/TheOfficialFloW/VitaShell)
- About 2.5 GB free on the memory card
- Only if you build the VPK yourself instead of downloading it: a Mac with Apple silicon or an x86-64 Windows PC
  (see [Build](#build)). These are the two kinds of computer the build is tested on.
- [PSVshell](https://github.com/Electry/PSVshell) is optional but recommended in this playtest state: overclocking
  the CPU to 500 MHz with it increases performance.
- [CapUnlocker](https://github.com/GrapheneCt/CapUnlocker) is optional but recommended: it lets the port use the Vita's fourth
  CPU core.

The port sets the Vita's CPU and GPU clocks itself, so the game runs without an overclocking plugin.

## Install

1. Download `NFSU2VITA.vpk` from the [Releases](../../releases) page. You can also build it yourself from your game
   folder (see [Build](#build)).
2. Copy `NFSU2VITA.vpk` to the Vita and install it with VitaShell. Test builds are named
   `NFSU2REVD-combined-test<N>.vpk` and install the same way. With VitaShell's FTP (Select in VitaShell starts it),
   put the VPK in `ux0:downloads/`, then open it there in VitaShell and confirm the install. An update installs over
   the app and keeps the data folder.
3. On your computer, open the game folder (the one with `SPEED2.EXE`) and copy **everything inside it**, every file
   and folder including `MOVIES`, to `ux0:data/NFSU2REVD/` (VitaShell's FTP or USB mode works).
   `SPEED2.EXE` must end up at `ux0:data/NFSU2REVD/SPEED2.EXE`, not in a subfolder.
   The folder is named after the app's title ID, so it is not shared with danos' `NFSU2VITA` port. A folder of an
   older build, `ux0:data/NeedForSpeedUnderground2/` (or the short `ux0:data/NFSU2/`), is still used while
   `ux0:data/NFSU2REVD/` has no `SPEED2.EXE`; see [Moving from the old folder](#moving-from-the-old-folder).
4. Start the game from the home screen.

Optional: to host races in free roam, also copy `server.dll` and `server.cfg` from the PC game folder (patch 1.2)
next to `SPEED2.EXE`. For free roam with other players, copy the settings file as described under
[Free roam with other players](#free-roam-with-other-players).

If the game closes right away, `ux0:data/NFSU2REVD/NeedForSpeedUnderground2.log` says what is missing.

Your career is saved in `ux0:data/NFSU2REVD/save/`. Copy that folder to back it up.

The app's title ID is `NFSU2REVD` (it installs to `ux0:app/NFSU2REVD`). Builds before 0.9.0 used `NFSU2VITA`, so
they install as a separate app. Delete the old `NFSU2VITA` app in VitaShell once the new one works, and move any
per-game plugin entries (a `*NFSU2VITA` section in `ur0:tai/config.txt`, a PSVshell profile) over to `NFSU2REVD`.

### Moving from the old folder

Builds before the folder rename kept the game in `ux0:data/NeedForSpeedUnderground2/`, the same folder as danos'
`NFSU2VITA` port. The game still starts from it while `ux0:data/NFSU2REVD/SPEED2.EXE` is missing, and its log then says so.
To move over, in VitaShell:

- **Only this port installed:** rename `ux0:data/NeedForSpeedUnderground2` to `NFSU2REVD` (Triangle, Rename).
  Saves, settings, mods and the free roam `.ini` all move with it, and nothing is copied.
- **Keeping danos' port too:** copy the folder and rename the copy to `NFSU2REVD` (it needs as much free space
  again, about 2.7 GB). From then on each app has its own saves and settings.

### Icon and LiveArea images

The downloadable VPK has the game's logo on its icon and LiveArea start button. The images in this repository are
plain ones with the game's name as text; a script makes the logo ones from your own game files. It needs only
[Python 3](https://www.python.org/downloads/) and a copy of this repository.

If you build the VPK yourself, `tools/build.py` makes the logo images from your game folder as part of the build.
To put them on a VPK that has plain ones, without building again:

```sh
python3 -I tools/vita/livearea_art.py "<game folder>" --vpk NFSU2VITA.vpk
```

```sh
python3 -I tools/vita/livearea_art.py --images "<your folder>" --vpk NFSU2VITA.vpk
```

### PC save files

Save files from the PC game work. On the PC each profile is a folder named after the profile, in
`%LocalAppData%\NFS Underground 2\`. Copy that folder, with the file inside it, to

```
ux0:data/NFSU2REVD/save/NFS Underground 2/<profile name>/
```

so a profile called `Player` ends up as `ux0:data/NFSU2REVD/save/NFS Underground 2/Player/Player`. 

### Movies

The game's movies are the `.vp6` files in its `MOVIES` folder, and the port needs them there. On their own they
are decoded in software. Converted `.mp4` files beside them are optional and faster; `movies=vp6preferred` (the default) uses them when present, `movies=vp6only` always decodes the `.vp6`.

## Controls

The Vita appears to the game as a PlayStation 2 controller. Control Type 1, the default, is shown below; change the
controls in the game's Options > Controls (Joypad Configuration). Text fields, such as a profile name, open the Vita
keyboard, the touch screen taps menu items like a mouse click.

The touch screen is also used in Career free roam to handle Enter Race / Shop, and opening the World map, SMS and Career statistics menus.

![Control Type 1 on the Joypad Configuration screen](images/controls/readme_controls_type1.png)

The rear touch pad is split into four quadrants: L2 and R2 at the top, L3 and R3 at the bottom. 

![Rear touch pad quadrants](images/controls/readme_rear_pad.png)

Extra buttons in this fork (free roam online, and Vita Settings). Horn, Drift Mode and Quick Chat are set in Options > Controls > Customize, with Hold or Press:

| Button | Action |
|--------|--------|
| Select + Up | Vita Settings |
| Right stick (while the Control Type leaves it free) | Turns the chase camera round the car (`camera_stick`, on by default; in hood and bumper views down looks back). With `camera_stick=off` it is free look: let go under 120 degrees round and it eases back (`free_look_ease_back`) |
| Triangle, then a D-pad direction, then the same direction | Online free roam: quick chat, a group then its phrase (see [Quick chat](#quick-chat)); Circle goes back, Triangle again closes it |
| Triangle, then Select | Online free roam: type a message to a friend on the Vita keyboard |
| Triangle, then the button shown at Add friend | Online free roam: ask the player nose to nose with you to be friends |
| Read SMS (the phone), then L / R | The phone's Friends, Nearby, Races and Tracks pages: Cross join or travel, Triangle invite or host, Square More (see [The phone](#the-phone-friends-nearby-races-and-tracks)) |
| Square on the garage's car select | Career: Trade Car (see [Career](#career)) |
| Start, then Save | Career free roam: save from the pause menu |
| Red HORN button on screen, or the Horn button set in Customize (off by default) | Online free roam: horn (`horn_button`) |
| Hold D-pad Right (Customize: Drift Mode) | Online free roam: drift mode on or off (`drift_button`) |
| D-pad Left, then No to the GPS question | Fast travel to the place picked on the World Map (`fast_travel`) |
| Select + L, with the car standing | Online free roam: show-off, opens the hood, then the trunk, the doors, all, and closes them |
| D-pad Up at a race spot | Online free roam: open a lobby (at a career race the game's card asks Solo or Multiplayer) |
| Hold D-pad Left at a race spot | Online free roam: join the lobby open there |
| D-pad Up / hold D-pad Down, hosting | Online free roam: start the race / Friends only on or off |
| Hold Start + Select for 2 seconds | Online race trip: call it off if the menus stop answering |

A short press of a D-pad direction still does what the Control Type gives it (Change Camera, World Map, Read SMS);
only holding it does the horn or drift (a tap reaches the game even when a slow frame comes between).

## Settings

### Vita Settings

**Vita Settings**, the main menu icon where Online was (Online is not offered), opens the game's own Options screens
with the settings of the browser version's Settings page that the Vita has, in the same groups: Multiplayer, Free
Roam, Free Roam extras, Social (friends, crews and quick chat), System (Sound and Display, each under its own
heading), Performance, Game, Saves, Mods (NFSU2 Revived, free roam, EU Car Content, Extra Options rows, Stance,
Show hidden races and GPS distance, each switched on or off) and Career (Race again). It is also the last icon in the game's Options, and Select + Up opens it
from any front-end menu (not in a race). Pick a group, then change a setting with left and right as in the game's options; Cross on a text
setting, such as a name or the passphrase, opens the Vita keyboard. Each page has 13 rows at most; Social edits quick
chat one group at a time, and the Car Shop's Stance page (Customize > Body Shop > Stance) uses the same screens for
the car's own rows. Each change is saved at once to the same files as
a hand edit and as the start-up screen's: `NeedForSpeedUnderground2.cfg` and free roam's `scripts/NFSU2FreeRoam.ini`.
`log_info` and the garage stick settings apply at once; the others apply when the game starts again, and the game says
so the first time one changes. The last icon, **Save and Restart**, restarts the game. The passphrase is never shown or
logged once typed. `options_menu=off` leaves the icon out.

**Saves** syncs your career with nfsu2.xyz's cloud saves, as the browser version does, under the passphrase set in
Multiplayer: Sync takes whichever side is newer (and asks when both changed), Upload and Download replace the other side. Before a download
replaces them, the saves on the Vita are kept in `save_backups` (the last five).

### Start-up screen

The VPK holds two programs: `eboot.bin`, a small launcher with the start-up screen and settings manager, and
`game.bin`, the game. 

Each time the game starts it first shows a short screen: press START to open the settings manager, or any other
button to start the game at once; after 3 seconds it starts by itself. `show_configurator_on_boot=off` in the settings file turns the screen off: the launcher then starts the game
at once.

The manager has two tabs, switched with L and R: **Mods** for PC mod features (see [Mods tab](#mods-tab)) and
**Config** for the port's own settings, every key of the settings file by group. Triangle shows or hides the dev settings (`dev_` keys and the Developer group) on Config, and the mod settings the port does not support yet on Mods; both start hidden.

### Mods tab

The start-up screen's Mods tab switches PC mod features the port has rebuilt itself, grouped by the mod they come
from. Each feature keeps its setting in the mod's own settings file, shared with the PC game, so a PC mod
user's file works as it is. The game is vanilla by default: with no settings file a mod is off, and a key (or section)
missing from the file leaves the game as it is for that key, unlike the PC mod, which then uses its own default. Each
row's default is the value that leaves the game unchanged; three Extra Options keys have none (`[LapControllers]
Minimum`, `[Drift] MaximumMultiplier`, `[Gameplay] StartingCash`), so their first choice is Vanilla, which leaves the
key out of the file. Without the file, Save creates it with every key at that vanilla value except the ones you
changed; with an existing file only the changed keys are changed in place (Vanilla removes the key's line), every other
line left as it was. Numbers step with Left and Right within the mod's range, Square sets a row back to vanilla, and
holding Select does that for the whole tab.

A switch shows On only when the game will run it: the settings file has it on and the files it needs are there. With
files missing it shows Off, whatever the settings file says, and the file is left as it is.

The settings files are under the game folder, `ux0:data/NFSU2REVD/`, and can be edited by hand.

The same settings are also in the game, in the pages they belong with (each takes effect at the next start):
Vita Settings > Game (starting cash, unlock all things, any track in any mode, minimum and maximum laps, percent on
1-lap races, Free Run track select), Free Roam extras (the four drift settings), System (neon brightness, visual
rating), Mods (outrun in Quick Race, outrun track select, subtitles, special vinyls, the two barrier removals, EU Car
Content), and Options > Controls (hidden camera modes). Vanilla removes the key from the file, as the Mods tab does.

| Entry | Settings file | Needs |
|-------|---------------|-------|
| ExtraOptions 5.1.0.1340 by ExOpts Team: EU Car Content | `scripts/NFSU2ExtraOptionsSettings.ini`, `UnlockRegionalCars = 1` in `[Gameplay]` | `CARS/CORSA` and `CARS/PEUGOT106`, each with `GEOMETRY.BIN`, `TEXTURES.BIN`, `VINYLS.BIN` and `PARTS_ANIMATIONS.bin`, copied from a European PC copy of the game; switching it on offers to download them from MediaFire, via nfsmods.xyz (119 MB free space), or unpacks your own `Regional US and EU Cars.zip` (below) |
| ExtraOptions 5.1.0.1340 by ExOpts Team: the options below | the same file, `[LapControllers]` `Minimum`, `Maximum`; `[Drift]` `MaximumMultiplier`, `PlusSign`, `ShowWithoutMultiplying`, `HideNiftyDriftMessages`; `[Menu]` `ShowOutrun`, `ShowSubs`, `ShowSpecialVinyls`, `AnyTrackInAnyRaceMode`, `FreeRunTrackSelect`, `OutrunTrackSelect`; `[Gameplay]` `EnableHiddenCameraModes`, `RemoveRaceBarriers`, `RemoveLockedAreaBarriers`, `ShowPercentOn1LapRaces`, `StartingCash`, `UnlockAllThings`, `NeonBrightness` | nothing more |
| NFSU/NFSU2 Visual Reputation Remover 1.1 by thelink2012: Visual Rating Removal | `scripts/NFSU2VitaNoVisualRep.ini`, `RemoveVisualRep = 1` in `[NFSU2]`; the mod has no settings file, so the port's own | nothing more |

To install without the launcher's download, put the zip in `mods/downloads/` in the game folder
(`ux0:data/NFSU2REVD/mods/downloads/`) and switch the mod on. Make the
folder yourself; the launcher only reads it and never changes or deletes anything there. The zip must be the MediaFire
one (nfsmods.xyz's own zips hold only a link), under its exact name, upper or lower case:

- EU Car Content: `Regional US and EU Cars.zip` or `Regional_US_and_EU_Cars.zip` (73 MB; the pack has no version).
- Development builds, Bayview's Best Car Pack 2.0.1 by moses: `Bayview's_Best_Car_Pack_v2.0.1.zip` (72 MB).

NFSU2 Unlimiter 3.1.1.1337 by nlgxzef has nothing on the Mods tab: its switches come only from a mod package's
settings file or one placed by hand as `scripts/NFSU2UnlimiterSettings.ini`. The game reads that file as the PC does,
and a key missing from it leaves the game as it is:

- `EnableExtraCustomization` in `[Main]` needs `scripts/UnlimiterData/_General.ini` and the cars' `<car>.ini`
  (`[BodyShop]`, `[Specialties]`), `_RimBrands.ini` for the rim brands, and car parts named as `_General.ini`
  describes. With it on, Extra Options' `NeonBrightness` has no effect (Unlimiter draws all neon at the game's
  brightness).
- `DisappearingWheelsFix` in `[Fixes]` draws every part cull zone of every car, so open-wheel add-on cars keep their
  wheels (more draws).
- `CabinNeonFix` in `[Fixes]` draws cabin neon parts from the mod's neon menu (Extra Customization with `CabinNeon` in
  `[Specialties]`, default 1); a missing cabin neon part counts as none, where the PC mod reads a null pointer.
- `FNGFix` in `[Fixes]` needs `scripts/UnlimiterData/_FNGFixes.ini` naming the menus and objects to clone.
- `ExpandMemoryPools` in `[Misc]` is not available on the Vita and is ignored. Its doubled pools need about 123 MB more
  than the game's 196 MB memory area.

underground2.net has the first four at 1 in its own file; Bayview's Best's install has `DisappearingWheelsFix` at 0 and
the other three at 1.

### Settings file

With nothing changed the game runs locked to 30 frames a second, in widescreen, with the touch screen as a replacement for a mouse.

Two fixes from NFSU2 Extra Options are always on and have no setting: cracked glass and other car damage show
outside the crash camera too (DamageFix), and the Megalow performance shop shows its own scenery (MegalowPartsFix).
NFSU2 Unlimiter 3.1.1.1337's car capacity fixes are always on; they change nothing until added cars exist. So are
its four per-car render settings, `LinkLicensePlateToTrunk`, `ShowTrunkUnderInFE`, `RemoveCentreBrakeWithCustomSpoiler`
and `HasSunroof` in `[CarRenderInfo]` of `scripts/UnlimiterData/<car>.ini`: a car without the file or the key keeps the game's own value.
While `scripts/NFSU2UnlimiterSettings.ini` is in the game folder, whatever it says, cars also get Unlimiter's two render
changes, as on the PC: no tire mask, and LOD A brakes in the game world.
Headlights can be bound in Options > Controls > Customize: each press switches the lights off, to low beam and to high
beam. It is on D-pad down in Control Types 2 to 4; Type 1 has none by default.

The first time the game starts it writes a settings file, `ux0:data/NFSU2REVD/NeedForSpeedUnderground2.cfg`.
Every setting in it is listed at its default behind a `#`. To change one, remove the `#` at the start of its line,
edit the value and start the game again, for example:

```
frame_rate=0
```

Delete the file to get a fresh copy on the next start.

| Setting | Values | What it does |
|---------|--------|--------------|
| `frame_rate` | `30` (default), `60`, `0` | Locked to 30 frames a second for steady pacing, each frame shown for one vblank, or unlocked |
| `rear_touch` | `on` (default), `off` | Rear touch pad L2, R2, L3, R3 (unbound until set in Options > Controls) |
| `garage_stick` | `on` (default), `off` | The right stick turns the car in the garage and customisation menus. `garage_stick_deadzone` (default `30`, percent, 0 to 70) tunes it. The right stick does not move menu selections |
| `free_look_deadzone` | `30` (default), `0` to `70` | Dead zone of the right stick for free look |
| `stick_cone_angle` | `25` (default), `0` to `45` | Steer/throttle stick: degrees off its axis that still count as a full push; `0` is the PC game's way |
| `dev_world_lod_pixels` | `64` (default), `0` (off), a width in pixels | Experimental. Scenery narrower than this on screen uses its simpler model. `128` gives more speed; higher values show more pop-in. The old name `world_lod_pixels` still works |
| `dev_world_min_pixels` | `4` (default), `0` (off) to `64` | Experimental. Scenery smaller than this on screen is not drawn. More speed, more pop-in. The old name `world_min_pixels` still works |
| `optimised_particles` | `on` (default), `off` | Cheaper tyre smoke and other particles with a picture close to the original, or exactly as the original game |
| `music_hw_decode` | `on` (default), `off` | Music decoded by the Vita's hardware MP3 decoder instead of the game's own decoder, which frees the CPU. If the hardware decoder cannot start, the game's decoder plays it |
| `audio_mix_rate` | `0` (default: the game's choice, 44100 with the Vita preset), `32000`, `22050` | Rate the game mixes its sound at. `32000` matches most of the game's sounds and music and needs less CPU; `22050` is cheaper still but duller |
| `audio_mixer_split` | `on` (default), `off` | The sound mixer holds the game's sound lock for a shorter time, so the game waits on it less. Worth about 1 fps in busy races |
| `network` | `revived` (default), `direct`, `off` | The game's LAN and Online menus through the NFSU2 Revived server, over the Vita's own Wi-Fi network, or offline as before |
| `revived_server` | `nfsu2.xyz` (default), a host name | The NFSU2 Revived server (`network=revived`) |
| `revived_name` | empty (default: the Vita's user name), a name | The name other players see on the Revived server |
| `online_server` | `eahub.eu` (default), a host name or address, `off` | `network=direct`: the community server the Online menu uses in place of EA's closed servers |
| `show_configurator_on_boot` | `on` (default), `off` | The start-up screen before the game boots (see above) |
| `boot_race` | `off` (default), `on` | Skip the menus and start a test race |
| `log_info` | `off` (default), `on` | Write a detailed log to `NeedForSpeedUnderground2.log`, useful when reporting a problem. Errors are logged either way |
| `revived_passphrase` | empty (default), your passphrase | Your nfsu2.xyz passphrase, to play under the name it claimed (see [Your name on nfsu2.xyz](#your-name-on-nfsu2xyz)). Never shown or logged |
| `options_menu` | `on` (default), `off` | The Vita Settings icon in the game's menus |
| `fast_travel` | `on` (default), `off` | Fast travel from the World Map (see [Quality of life options](#quality-of-life-options)) |
| `skip_intro_movies` | `off` (default), `logos`, `opening` | Skip the EA, THX and notice movies at start-up, or those and the opening movie |
| `steering` | `analog` (default), `digital` | Steering as far as the left stick is pushed, or full lock (ramped) past half way, as a keyboard |
| `free_look_ease_back` | `on` (default), `off` | Free look: let go under 120 degrees round and the camera eases back; further round it cuts back |
| `horn_button` | `off` (default: the red horn button on screen), `dpad_left` (held), `dpad_right`, `rear_l3`, `rear_r3` | Free roam's horn |
| `drift_button` | `dpad_right` (default, held), `dpad_left`, `rear_r3`, `rear_l3`, `off` | Free roam's drift mode switch |
| `quick_chat_button` | `triangle` (default), any button name as for `horn_button`, `select` | The button held for free roam's quick chat |
| `horn_button_mode`, `drift_button_mode` | `hold` (default), `press` | Hold: the button works once held a quarter of a second and a tap is still its own; press: it is only the horn or drift switch |
| `headlights_mode` | `press` (default), `hold` | Headlights switch at each press, or only once the button is held a quarter of a second |
| `horn_touch_button` | `on` (default), `off` | The round red horn button on the right edge of the screen, above the N2O meter, in free roam |
| `crash_report` | `on` (default), `off` | Write a crash report when the game crashes (see [Crash reports](#crash-reports)) |
| `stall_seconds` | `8` (default), seconds | How long without a frame before a freeze report is written |
| `camera_stick` | `on` (default), `off` | While driving the right stick turns the chase camera round the car (hood and bumper views: down looks back); off is 0.9.0's free look |
| `camera_stick_speed` | `4` (default), `1` to `10` | How fast the right stick camera turns and comes back |
| `nitro_accelerates` | `off` (default), `on` | Nitro also gives full throttle, in every control scheme |
| `hold_binds` | empty (default), action names | Options > Controls > Customize's Hold rows: the game's actions that act only once their button is held a quarter of a second |
| `shared_binds` | empty (default), button names | Customize: buttons that carry a second action (one set to Press, the other to Hold) |
| `quick_chat_mode` | `toggle` (default), `hold` | Quick chat opens at a press and closes at the next, or is open while held |
| `movies` | `vp6preferred` (default), `vp6only` | Converted `.mp4` movies when present, or always the game's `.vp6` |
| `audio_block_ms` | `20` (default), `5` to `40` | Length of one sound output block; shorter lowers latency and costs more CPU |
| `audio_silence_db` | `-60` (default), `-90` to `0`, `off` | Sounds quieter than this are not mixed, saving CPU |
| `optimised_motion_blur` | `on` (default), `off` | Motion blur at half size, close to the original picture |
| `optimised_light_trails` | `on` (default), `off` | Light trails drawn only where there is light |
| `use_core3` | `on` (default), `off` | Use the Vita's third CPU core when it can be unlocked (CapUnlocker) |
| `core3_tasks` | `helpers` (default), `jobs` | Work on the third core |
| `texture_cache_mb` | `12` (default), `0` to `64` | Memory for kept texture levels |
| `texture_heap_mb` | `0` (default: no cap), MB | Largest size of the texture heap |

Horn, Drift Mode and Quick Chat are also rows at the end of Options > Controls > Customize: Cross then a button binds
them, Left and Right switch Hold and Press (Quick Chat: Toggle and Hold), Square sets Horn or Drift Mode off.
The game's own rows get the same switch (all but steering, Accelerate and Brake): Hold makes the action happen only
once its button is held a quarter of a second, so a tap does nothing (`hold_binds`, `quick_chat_mode`).

Settings that start with `dev_` are experiments that may change or go away. Their tuning keys were renamed too
(`dev_world_lod_min_tris`, `dev_world_lod_max_percent`, `dev_world_lod_min_width`, `dev_world_lod_signs`,
`dev_world_min_pixels_lights`, `dev_reflection_min_pixels`, and in `DEV_SETTINGS` builds `dev_smoke_skip`,
`dev_smoke_fade`, `dev_smoke_near`, `dev_smoke_mip`); the names without `dev_` are still read and the log notes the
new name.

The stick dead zone, outer limit and sensitivity are per stick in Options > Controls > Sticks (saved in `registry.txt`); the
old `stick_deadzone` and `stick_response` keys are read once to fill them in.

### Free roam settings file

`scripts/NFSU2FreeRoam.ini` (section `[FreeRoam]`) holds free roam's settings and nfsu2.xyz's mod switches. Vita
Settings writes the same keys. Keys marked *start* are read when the game starts.

| Key | Default | What it does | In Vita Settings |
|-----|---------|--------------|------------------|
| `Enable` | `1` (in the file) | Free roam with others on or off; without the file it is off | Mods > Free roam |
| `Name` | empty (profile name) | The free roam name (`revived_name` is the server's) | |
| `Room` | empty (main world) | Only players in the same world meet | Free Roam > World, Own world |
| `Crew`, `CrewColours` | empty | Up to 4 crews and their colours (6 hex digits each) | Social |
| `Collide` | `0` | `1` solid cars (experimental), `0` ghosts | Free Roam > Ghost mode |
| `MaxPlayers`, `MaxCars` | `8`, `2` | Group size, and players' cars shown at once | Free Roam |
| `CarPoolKB` | `24000` | Car memory in free roam, KB | |
| `Rate`, `Delay`, `Extrap` | the plugin's | Update rate, smoothing delay, prediction | Free Roam |
| `Names` | `1` | Names over players' cars | Free Roam |
| `Flag`, `ShowFlags` | empty, `1` | Your flag code (`gb`, `us`, `gb-eng`...), flags shown | Free Roam |
| `Races` | `1` | Races with other players from free roam | |
| `RaceRings` | `1` | Rings at race spots with no career marker | Free Roam |
| `QuickChat` | `1` | Quick chat on or off | Social |
| `QuickChatPhrases` | `0,1,...,14,152` | The sixteen phrases, group by group (up, right, down, left) | Social (per group) |
| `QuickChatGroups` | `hi,reply,drive,race` | The four groups' names | Social > Group name |
| `Blocked` | empty | Players you never see, by name, comma separated (up to 32) | Free Roam extras |
| `Horn` | `dual` | Your horn: `dual`, `single`, `truck`, `train`, `klaxon`, `cucaracha`, `clown`, `trombone`, `sputter`, `off` | Free Roam extras |
| `CarSounds` | `1` | Other players' engines, nitrous and hydraulics | Free Roam extras |
| `Stance` | `0` | Stance on your cars | Mods; Car Shop Stance page |
| `Plate` | empty (game's own) | Your license plate, up to 8 capitals and digits | Car Shop Stance page |
| `CorollaStickers` | `1` | `0` takes the Corolla's stripe and TWIN CAM 16 off | Car Shop Stance page |
| `HiddenRaces` | `0` | *start* The career's hidden races on the map | Mods |
| `GpsDistance` | `0` | *start* Distance under the GPS arrow | Mods |
| `RaceAgain`, `RaceAgainCount` | `0`, `3` | *start* Race again, and races back at a time (1 to 8) | Career |
| `Log` | `1` | Write `scripts/NFSU2FreeRoam.log` | Game > Free-roam log |
| `Port`, `Peers`, `Discovery`, `NetThread` | the plugin's | The PC plugin's LAN settings; best left as they are | |

Player messages, outruns with players, show-off, the drift angle meter, the 10 garage slots, unique parts after
Caleb and pause Save are always on and have no key.

### Quality of life options

All of these are in the settings file, and in the game: Steering and the rear touch pad in Options > Controls, the stick and camera settings in Options > Controls > Sticks, the rest in Vita Settings > Game:

- **Sticks:** dead zone, outer limit and sensitivity per stick are in Options > Controls > Sticks (Danos's 0.9.0 rows).
- **Digital steering:** `steering=digital` turns the left stick into a keyboard-style steer: pushed past half way it
  ramps to full lock in a quarter of a second and back when let go. The D-pad is not used.
- **Free look:** 0.9.0's free look (the right stick aims the race camera while the Control Type leaves it free), with
  this fork's ease-back: let go under 120 degrees round and it eases back; from further round it cuts back
  (`free_look_ease_back`).
- **Fast travel:** on the World Map, pick a place, Accept, and answer **No** to "Are you sure you want to engage the
  GPS system?": the car is put there. Yes sets the GPS route as before. As the PC mod NFSU2FastTravel does it.
- **Skip intro movies:** `logos` skips the EA, THX and notice movies, `opening` the opening movie too.

The Language row of the start-up screen's Config tab picks the game's language: `default` is the game's own, or
`french`, `german`, `italian`, `spanish`, `dutch`, `swedish`, `danish`, `korean`, `chinese` or `japanese`. It is kept
in `registry.txt` (the `Language` value, which the game reads itself), not in the settings file. A language is used
only if the game folder has its `LANGUAGES/<NAME>.BIN` and `memcard/LOCALE_<NAME>.loc`, copied from a PC copy of the
game that has them; if not, the game starts in its default language and `registry.txt` keeps your choice.


The first start writes graphics values tuned for the Vita. The game's own Display menu changes them, and they are
kept between sessions. The resolution stays at 960x544.

## Online and LAN play

The game's own network code runs as it does on a PC. Wi-Fi must be connected; without it the game says the network
is not available, as before. Two ways to play, chosen with `network`:

- **`revived` (default): the NFSU2 Revived server** ([nfsu2.xyz](https://nfsu2.xyz)), the server of NFSU2 in the
  browser. The Vita joins its virtual LAN over a secure WebSocket (`wss://nfsu2.xyz/lan`), the same link the browser
  game uses, with the same Winsock layer (nfsu2-web's `winsock.c` and `net_lan.c`, in `src/lib/winapi/revived`):
  - **Online:** the game's Online menu reaches the server's own lobby (any name logs in), as in the browser.
  - **LAN:** the LAN menu lists the races of everyone on the server who has it open, in the browser or on a Vita.
  The server sees the player under `revived_name`, by default the Vita's user name. The link connects when the game
  opens its LAN or Online screens and lets the server go 10 seconds after it leaves them.
- **`direct`: the Vita's own network.** LAN races with PCs running NFSU2 v1.2 and other Vitas on the same Wi-Fi, found
  by broadcast as on PC. Online: every `*.ea.com` name the game looks up goes to the community server in
  `online_server` (default `eahub.eu`), the same redirect the PC `eanationhub` mod uses, and the lobby link is plain
  TCP to port 20920 (the game's `*pcnfs05.ea.com` loses its `*`, which asked for SSL 2.0).

### Your name on nfsu2.xyz

The server sees you under `revived_name` (or the Vita's user name). A name someone has claimed on nfsu2.xyz with a
passphrase only works with that passphrase: set `revived_passphrase` (in Vita Settings > Multiplayer, Cross opens the
keyboard) to the one you use in the browser. Without it a claimed name gets an empty free roam.

### Free roam with other players

**Free roam with other players** (NFSU2 Revived's free-roam mod) installs the way the PC mod does. On PC it is
`NFSU2FreeRoam.asi` and `NFSU2FreeRoam.ini` in the game's `scripts` folder; on the Vita the code is built in, so only
the settings file goes there: copy [`extras/scripts/NFSU2FreeRoam.ini`](extras/scripts/NFSU2FreeRoam.ini) to
`ux0:data/NFSU2REVD/scripts/NFSU2FreeRoam.ini`. It has the PC plugin's settings (`Enable`, `Name`,
`Room`, `Crew`, `CrewColours`, `Collide`, ...) and writes `scripts/NFSU2FreeRoam.log`. The game side is the PC
plugin's (runtime/roam_game.c built as for Windows), run from the same place in the game's main loop; the cars of the
players near you come from the Revived server's free-roam hub, so this needs `network=revived`. Without the file, or
with `Enable = 0`, the game is as before.

[`extras/scripts/NFSU2FreeRoam.ini`](extras/scripts/NFSU2FreeRoam.ini) has the Vita's defaults: `MaxPlayers = 8` and
`MaxCars = 2` (the PC's 33 and 5 are too many for the Vita; every car shown is a car load) and `CarPoolKB = 24000`,
the car memory the Vita has been tested with. A car that does not fit is left out, not a crash. Vita Settings' Free
Roam and Social groups edit the same file.

On top of the PC plugin, the Vita draws what the browser version's page does:

- **Names** over the other players' cars (`Names = 1`), and the game's own player names.
- **Flags:** your flag before your name (`Flag`, a code such as `gb`, `us` or `gb-eng`; Vita Settings > Free Roam
  lists them), and the other players' flags before theirs.
- **Friends:** drive nose to nose with a player, open quick chat and pick Add friend to ask them to be friends;
  their answer shows in their name tag. Vita Settings > Social > Add friend by name asks by name.
- **Crews:** `Crew` and `CrewColours`, as on PC.

#### Quick chat

Press Triangle (`quick_chat_button`) in free roam: its menu opens under the Bank with four groups of phrases on the
D-pad (on the face buttons instead when the chat button is a D-pad direction) and Add friend. Press a direction to open
that group, then the same direction again to say its phrase (up, right, down, left); Circle (or L) goes back and
Triangle again closes the menu. With `quick_chat_mode=hold` the menu is open only while the button is held. What you
say shows after your name on other players' screens, and in the chat log on the left of everyone's near you (yours
too, as "You").

The sixteen phrases and the four groups' names are nfsu2.xyz's (the default layout is the browser's: groups hi, reply,
drive and race). Pick them in Vita Settings > Social: Group picks which group the rows below edit, then Group name and
the Up, Right, Down and Left phrases. They are kept in the ini as `QuickChatPhrases` (sixteen phrase numbers, group by
group) and `QuickChatGroups` (four group names from hi, reply, thanks, nice, drive, meet, race, react, help and quote).
The old `Say1` to `Say6` keys are no longer read.

With `quick_chat_button=select` the menu is Select's chords instead: Select + Down, Left, Right, Cross, Circle or
Square says the first six phrases (the first group and two of the second), Select + R is Add friend, and Up stays
Vita Settings.

Select with the menu open types a message on the Vita keyboard. nfsu2.xyz delivers typed messages to friends only
(claimed names, as in the browser version): it answers the friend whose message came last (within 2 minutes), else
the menu asks "Message who?" with four friends on the directions. Friends' messages show in the chat log on the left,
gold, with their name, and in the phone's Inbox.

### The phone: Friends, Nearby, Races and Tracks

The game's own SMS screen (the Cingular phone: Read SMS on the D-pad, or the touch screen's SMS) has pages of ours
before Inbox, Game Tips, Special Events, Rachel and Unlocks; L and R (or the D-pad's left and right) move between
them, and it opens on the page it was on last. Each row has a status dot in place of the envelope: green here, amber
in a lobby, grey in the menus or full, a grey ring not here.

- **Friends:** your friends list on the server (here or not), then crew-mates here.
- **Nearby:** the players in free roam with you.
- **Races:** the open race lobbies. Triangle hosts a lobby at the race start you are at.
- On a player or lobby, **Cross** joins that race lobby from wherever you are and the phone closes; **Triangle**
  invites the player to the lobby you host (their invite shows on their Friends row for Cross); **Square** is More:
  Go to (your car behind theirs), Message, Remove friend and Block.
- **Inbox** also lists friends' messages after the game's own: Cross replies on the Vita keyboard, Square deletes.
- **Tracks** (career free roam, even with free roam with others off): Cross on a row loads free roam on that race
  track's own map (drag strips, drift arenas, Street X tracks and speedways), or back to the city where the car left,
  once the phone is closed. A trip goes only while you drive alone: not in the prologue, an outrun, a lobby or a timed
  task. On a track's map the World Map stays shut, no tuners come for outruns, a pause menu Save loads back in the city,
  and free roam with others meets the players at the same spot only.

The pages of players and lobbies need free roam with others on.

### Races with other players

As on nfsu2.xyz, races start from free roam (`Races = 1` in the ini). A lobby another player opens at a race spot
shows over it and on the World Map. At a race spot the lobby panel on the left lists the players and the buttons:

- **D-pad Up** opens a lobby of your own. At a career race the game's own card asks Solo or Multiplayer.
- **Hold D-pad Left** joins the lobby open there. The panel says why when you can't join (full, or the host lets in
  only lower stages).
- **Hosting:** D-pad Up starts the race once a second player is in; holding D-pad Down switches Friends only on or off.
  Drive away to call it off.

Everyone then goes through the game's LAN menus to the race and back to free roam by themselves. If the menus ever
stop answering, hold Start + Select for 2 seconds to call the trip off.

Hosting runs the PC game's own LAN server: `server.dll` and `server.cfg` from patch 1.2 must be next to `SPEED2.EXE`.
Without them, or when guest memory has no room for the server, the Vita only joins, and the panel says why.

**Race rings:** where a race's career marker is gone (won, or not open in your career yet), the game's own ring for
that race type is drawn on the ground, and another ring (`RingLobby`) while a lobby is open there. `RaceRings = 0`
or Vita Settings > Free Roam turns them off.

### Free roam extras

NFSU2 Revived's other free-roam features. Player messages, outruns and show-off are always on, as on nfsu2.xyz;
the others have a row in Vita Settings > Free Roam extras and a key in the ini:

- **Player messages:** a line at the top of the screen when a player joins, leaves, goes into a race or
  opens one nearby. Never while you race.
- **Outruns with players:** stay close to another player and the outrun icon comes up; Engage challenges
  them to the game's own outrun, or to a drift battle when your drift mode is on.
- **Drift mode** (hold D-pad Right, `drift_button`): free roam scores your drifts. The score uses the drift event's
  own font, colours and place under the rear view mirror, with Best, multiplier, Total and the drift angle in a box
  under the Bank; in a drift battle a second box shows the time and both players' points.
- **Horn** (`Horn`): the red button on screen or a bound button; the players near you hear it, in one of nine sounds.
- **Other players' car sounds** (`CarSounds`): their engines, nitrous and hydraulics, with the game's own sounds.
- **Show-off:** Select + L with the car standing opens the hood, the trunk, the doors; players near you
  see it.
- **Blocked players** (`Blocked`): names you and they never see each other in free roam.

### Stance, Hood off and car looks

Customize's Body Shop has a **Stance** entry after Rims (`Stance = 1` in the ini, or Vita Settings > Mods; moving any
row turns it on). Its page, for the car you drive:

- **Front and rear camber, front and rear offset, tire width**, as Archie's Stance Mod does on nfsu2.xyz.
- **Front and rear ride height:** how low or high the body sits;
  the body tilts when they differ.
- **Wing:** Removed takes the car's spoiler off; your spoiler part stays yours.
- **Hood:** Removed takes the car's hood off and shows its engine, in races, free roam and the menus; your hood part
  stays yours.
- **License plate** (ini `Plate`): up to 8 capitals and digits on your plate, the same on every car, on your car at
  once; empty is the game's own.
- **Corolla stickers** (ini `CorollaStickers`, shown only while you drive a Corolla): Off takes the GT-S stripe and
  TWIN CAM 16 stickers off every Corolla you see, from the next time it loads; the badges stay. Only on your screen.

Stance, ride height, wing and hood are kept per car in the profile's `MODPARTS.DAT`, as the browser version keeps
them. The car in the main menu is drawn with them too; the car lots show the dealer's cars without them. Players near
you in free roam see your stance, ride height, wing, hood and plate.

### Status and limits

Free roam on nfsu2.xyz, names, flags, quick chat and races from free roam have been played on a real Vita. Other
players' cars still cost a short dip when they load in. Still rough:

- Hosting needs `server.dll`, `server.cfg` and a block of free memory set aside early; after a long session it can
  be unavailable until the game restarts.
- Stance, Hood off and the free-roam extras are new and only lightly tested on hardware.
- The nfsu2.xyz features added in test33 to test42 (phone pages, career, map and HUD, car looks, vinyls, mod packs,
  data folder) are the newest. The 10 garage slots are confirmed working; Race again, same weather, car meets, unique
  parts after Caleb and Art Factory 28 to 34 are not yet tried on hardware. The **Tested** column of the
  [Feature reference](#feature-reference) has each one.

With `log_info=on` the link logs its steps with a `revived:` prefix (`ws2_32:` in `direct` mode), which helps when reporting
a problem. In `direct` mode, the race link uses UDP port 3658, which the Vita also uses for ad hoc play; if binding it
fails, the log says so.

## Career

nfsu2.xyz's career changes, always on unless a setting is named:

- **10 garage slots:** the career's car select has slots 6 to 10 after the game's 5; slots open two per stage instead
  of one. Slots 6 to 10 are saved beside the profile as `save/NFS Underground 2/<profile>/GARAGE.DAT` (the browser's
  file); the profile itself stays a stock one.
- **Trade Car:** on the garage's car select with 2 cars or more, Square (Trade Car) asks the game's own question and
  sells the car for 80 % of the money spent on it. Slot 1 always keeps a car.
- **Save in the pause menu:** career free roam's pause menu has Save after Return to Explore Mode, which saves with the
  car's place kept. Greyed out with no profile, in the prologue, in a free roam race lobby and while a save runs.
- **Unique parts after Caleb:** once Caleb is beaten, the unique visual parts (the wide body kits and the other outrun
  rewards) are in every career car's shops.
- **Race again** (Vita Settings > Career, off at first; ini `RaceAgain`): races you won in the career's finished stages
  come back on the map, `RaceAgainCount` at a time (1 to 8, 3 by default), a new pick after each race, and winning one
  pays its prize again. A replay skips the race's after-movie. No on a won race's card keeps it won. Untested on
  hardware so far.
- **Tracks:** see [The phone](#the-phone-friends-nearby-races-and-tracks).

## Map and HUD

- **Show hidden races** (Vita Settings > Mods; ini `HiddenRaces`, read at start-up): the career's 33 hidden races on
  the map like the others, as MaxHwoy's Show Hidden Races mod on nfsu2.xyz.
- **GPS distance** (Vita Settings > Mods; ini `GpsDistance`, read at start-up): the distance to the GPS destination
  under the GPS arrow, in your Speedometer Units, as roman01la's GPS Distance on nfsu2.xyz.
- **Same weather:** in free roam with others, the rain follows the clock (UTC), so every player near you has the same
  weather. Solo, races, the Dyno Shop and LAN keep the game's own.
- **Bank and top-left box:** in career free roam the Bank shows for a while after money changes, at the start and after
  a menu; the top-left D-pad box shows only with a message, a marker, a door or an outrun's tuner, as on nfsu2.xyz.
- **Chat log:** on the left, starting below the D-pad's arrow.

## Mods

### EU Car Content (from NFSU2 Extra Options)

The European Vauxhall/Opel Corsa and Peugeot 106 can be listed in the US game (car lot, customisation and
opponents), as Extra Options' Unlock Regional Cars does on the PC. It works the same way: put the mod's settings file,
`scripts/NFSU2ExtraOptionsSettings.ini`, in the game folder (`ux0:data/NFSU2REVD/`) with
`UnlockRegionalCars = 1` in its `[Gameplay]` section, and copy the `CARS/CORSA` and `CARS/PEUGOT106` folders (each with
`GEOMETRY.BIN`, `TEXTURES.BIN`, `VINYLS.BIN` and `PARTS_ANIMATIONS.bin`, the files every racing car has) from a
European PC copy of the game. As on the PC, a settings file without the key or its section counts as on. Without the
settings file at all (where the PC mod would be on), with the key at `0` or with any of those files missing it stays
off, and the log says what it needs. The game reads the file at start-up and never writes it. Based on Extra
Options' option (see [THIRD_PARTY.md](THIRD_PARTY.md)); none of its code is used.

### Installing mods

Mods go in the same places as on the PC, so a PC mod's files and settings drop in the same way: settings files in
the game folder's `scripts` folder with the PC mod's own file names and keys (`scripts/NFSU2FreeRoam.ini`,
`scripts/NFSU2ExtraOptionsSettings.ini`), and asset files over the matching paths in the game folder. The Vita cannot
run `.asi` plugins; the mods above are built into the port and only read their settings files.

### Vinyls

- **Hidden vinyl category:** the vinyl shop (Customize and the career's Graphics shops, Paint > Vinyls) lists the game's
  hidden category after Sponsor, for the cars that have any. With Extra Options' `ShowSpecialVinyls` there is still one
  Special category, not two.
- **Art Factory 28 to 34:** the Japanese release's Art Factory designs join the Art Factory category after 27, on every
  car, once nfsu2.xyz-style vinyl packs are in `VINYLPACKS/CARS/<car>/VINYLS.BIN` in the game folder (made with
  nfsu2-web's `tools/vinylpacks.py` from a PC mod with those vinyls; neither is part of this repository). Without the
  packs nothing is added. Untested on hardware.

### Mod packs

nfsu2.xyz's mod packs work as in the browser: a file in `MODPACKS/<mod>/<game path>` or `VINYLPACKS/<game path>` in
the game folder (a VPAK: a header, the changed head and tail of a game file, and the game file's own size) is read in
place of that game file, with the unchanged middle taken from your own copy. A pack whose game file has a different
size is ignored. The packs are scanned once at start-up.

- **Open construction tunnel** (roman01la's, a download on nfsu2.xyz's Mods page for the PC game): copy its
  `MODPACKS/TUNNEL` folder to `ux0:data/NFSU2REVD/MODPACKS/TUNNEL`. The tunnel is open in free roam; races load the
  game's own city (an extra Loading between free roam and a city race). Its PC plugin's other changes (ends by career
  stage, the reset key) are not on the Vita.

### Other PC mods

All mods are untested at this stage. The only kinds that could work are PC mods that change `SPEED2.EXE` and/or the
game's asset files. They may cause crashes or major performance problems.

The port does not check `SPEED2.EXE` on the Vita. A VPK is built from one particular executable, so a different one
beside it may crash or misbehave.

### Crash reports

Each start keeps the last run's log as `NeedForSpeedUnderground2.previous.log`, so closing the game no longer loses it.
When the game crashes with `kubridge.skprx` loaded (it is under `*KERNEL` in `ur0:tai/config.txt` on most setups that
run Vita ports), it writes `crashes/crash-<date>-<time>.txt` in the game folder: what failed, the registers, the code
addresses on the stack and the last log lines, info lines included even with `log_info` off. Without kubridge a guest
trap or a fatal error still writes one, without the registers. The next start shows a notice naming the report, and
copies the crashed run's log beside it as `crash-<date>-<time>.log`. When the game stops drawing frames for 8 seconds
(`stall_seconds`), the stall reports go to `crashes/freeze-<date>-<time>.txt` in the same way.

The system's own crash dump (`ux0:data/psp2core-*-eboot.bin.psp2dmp`) holds the same last log lines. To read a report
or a dump against the build that crashed:

```sh
python3 tools/vita/crashdump.py crash-20261121-233122.txt --elf build-vita/NFSU2VITA.elf
python3 tools/vita/crashdump.py psp2core-1795202539-0x00002d2389-eboot.bin.psp2dmp --elf build-vita/NFSU2VITA.elf
```

`sub_XXXXXX` in its output is the translated `SPEED2.EXE` function at guest address `XXXXXX`. Keep the `.elf` of each
build you hand out: the addresses only make sense with the matching one.

## Known issues / caveats

- The game aims for 30 fps and drops below it in busy moments: race starts, heavy smoke and dense traffic. Graphics
  settings above the vita preset make this much worse.
- At lower settings the framerate is very stable and can even hit 60fps during gameplay if the framerate is set to unlocked mode.
- On-screen button prompts show PC key names, such as "Enter", not Vita buttons.
- World objects sometimes show the wrong texture for a while. A fix is in testing.
- Online play is new: hosting races needs the PC game's `server.dll` and `server.cfg`, and other players' cars
  loading in free roam still cause short dips; see [Status and limits](#status-and-limits).
- Sound bug where sometimes the music continues playing after entering the pause menu or changing scenes.

### NFSU2 Extra Options

With its settings file in place the game works as with Extra Options 5.1.0.1340 on the PC for the options in the Mods
tab table, for each key the file has: a key that is missing leaves the game as it is, including the changes the mod
would make whatever the key says (the lap limits, the drift multiplier's thresholds and score factor, the game region,
the starting cash of a new career, the neon brightness). The hotkeys, the weather, sound and window options and the rest stay unsupported and are
never read. The port changes the same game code and data the mod changes, and reads the values the same way: a key
that is not a number takes the mod's code default, a decimal that is not a number reads as 0. `AnyTrackInAnyRaceMode`
and `UnlockAllThings` are read at start-up only; there is no hotkey.

## Build

You need your installed copy of the game and [Python 3](https://www.python.org/downloads/). One command does the
rest, on a Mac with Apple silicon or an x86-64 Windows PC (Linux is set up the same way but untested):

```sh
python3 tools/build.py "<folder with SPEED2.EXE>"   # -> build-vita/NFSU2VITA.vpk
```

It uses [VitaSDK](https://vitasdk.org) and [LLVM](https://llvm.org) (clang 22.1.8 or newer, with lld) if they
are installed, found through `VITASDK`, `NFSU_LLVM`, `PATH` or Homebrew, and [CMake](https://cmake.org) and
[Ninja](https://ninja-build.org) if they are on `PATH`. For anything missing it asks whether to download it or use a
folder you name. Downloads are pinned versions, checked against their publishers' checksums, about 1.1 GB in all on
Windows and 1.7 GB on macOS or Linux; they go once into `vita-tools` in your home folder, which later builds reuse
(`--download-tools` answers yes in advance). The first build takes a while; later ones only redo what changed.

By hand, with VitaSDK, LLVM, CMake 3.20 or newer and Ninja installed, from the repository root:

```sh
# 0. Where VitaSDK and LLVM are installed (your paths may differ)
export VITASDK=/usr/local/vitasdk
export NFSU_LLVM=/usr/local/opt/llvm

# 1. Recompiled game code from your game folder (about 5 minutes)
python3 tools/recompiler/generate.py --game ug2 --binaries "<game folder>" --out src/ug2/generated \
    --float-align all --inline-ftol2 --pure-natives --native-writes --promote-stack-slots --fold-rdata

# 2. Effect tables from the same executable
python3 -I tools/fx/fxtable.py --exe "<game folder>/SPEED2.EXE" --out include/winapi/d3d9_fxtables.h

# 3. Optional: icon and LiveArea images with the game's logo, from your game files
python3 -I tools/vita/livearea_art.py "<game folder>"

# 4. The VPK
cmake -S . -B build-vita -G Ninja -DCMAKE_BUILD_TYPE=Release -DNFSU_GAME_OPT=-O2
ninja -C build-vita                                    # -> build-vita/NFSU2VITA.vpk
```

- The port has only been tested with the executable named under [Requirements](#requirements). With any other the
  build prints a warning that it may not work and asks before continuing; see [Mods](#mods).
- The build uses the profile in `pgo/` by default; `pgo/README.md` explains how it was recorded.
- The icon and LiveArea images in `sce_sys/` are plain. Step 3 makes ones with the game's logo from your own game
  files into `sce_sys/game/`, which the build uses when it is there; run it before `cmake`. See
  [Icon and LiveArea images](#icon-and-livearea-images).
- Shaders ship prebuilt in `shaders/gxp/`.
- The build uses clang and lld only.

| Path | Contents |
|------|----------|
| `include/` | virtual x86 CPU, runtime, Win32 and platform headers |
| `src/lib/` | runtime: guest memory, threads, Win32, C runtime, Direct3D 9 and D3DX |
| `src/platform/` | Vita backend: GXM renderer, audio, input, sync, logging |
| `src/ug2/` | entry point, native replacements of game functions |
| `src/mods/` | the PC mods, a folder each: settings, downloads, installers |
| `src/launcher/` | the launcher (`eboot.bin`): starts the game, the settings manager, mod downloads |
| `shaders/` | Cg shaders and compiled binaries |
| `tools/` | recompiler and build scripts |

### Build options

These are CMake options. A normal build sets none of them; to change one, add it to the `cmake` line of step 4, for
example `-DDEV_SETTINGS=ON`.

| Option | Default | What it does |
|--------|---------|--------------|
| `NATIVE_FUNCTIONS` | `ON` | Uses the port's hand-written native versions of game functions. `OFF` uses their translated originals |
| `AUDIO_FAST_PATHS` | `ON` | Uses the native and NEON routines in the audio mixer. `OFF` uses the plain ones |
| `RENDER_FAST_PATHS` | `ON` | Uses the fast paths of the Direct3D layer and the renderer. `OFF` uses the straightforward ones |
| `DEV_SETTINGS` | `OFF` | For development: the settings file can switch each of these choices one by one, without a rebuild |
| `NFSU_LAUNCHER` | `ON` | The VPK's `eboot.bin` is the launcher (start-up screen and settings manager) and the game is `game.bin`. `OFF` packs the game alone as `eboot.bin`. `build-vita/NFSU2VITA.self` is the game alone either way |
| `DEV_TOOLS` | `OFF` | For development: compiles the diagnostics from `src/dev` (hitch log, mixer counters, benchmark figures, test driver, scene log). Releases do not include them |

With `DEV_SETTINGS=OFF` the three choices are fixed when the program is compiled, and settings for them in the
settings file are ignored. With `DEV_SETTINGS=ON` each choice has its own key there, for example `matrix4_native=off`,
and the option above is only its default. The first lines of the log say which kind of build is running when
`log_info=on`.

With `DEV_TOOLS=OFF` the settings of those diagnostics (`hitch_log`, `dev_mixer_stats`, `scene_log`, `scene_log_frames`, `offload_count`, `d3d_record_test`,
`benchmark_seconds`, `benchmark_window`, `benchmark_frames`, `benchmark_exit`, `boot_drive`, `boot_drive_seed`) are ignored.

## Changelog by test build

Test builds of this fork, newest first, as built from this repository (the VPKs are not published). Each entry is
what changed since the one before.

| Build | What changed |
|-------|--------------|
| test42 | Game folder is `ux0:data/NFSU2REVD/` (the first of `NFSU2REVD`, `NeedForSpeedUnderground2`, `NFSU2` holding `SPEED2.EXE`); free roam's ini and log follow it. Same code as `main` at this README |
| test41 | Race again (Vita Settings > Career) |
| test40 | Free roam: other players' cars use simpler models sooner; lobby races timed on their own frame part |
| test39 | Fewer frame dips: stance log lines once per car, the free roam log written on its own thread, show-off animations loaded apart from a car's heavy step; one Special vinyl category |
| test38 | Fix for test37's crash at boot (mod packs scan) |
| test37 | Hidden vinyl category, chat log lower, Bank and top-left box only when needed, mod packs (`MODPACKS`, `VINYLPACKS`), Art Factory 28 to 34, open tunnel in free roam only, Corolla stickers row, phone Tracks page |
| test36 | Garage fixes (shop buys from slots 6 to 10, `GARAGE.DAT` written reliably), pause Save icon; car lots without stance; player messages, outruns, show-off, drift angle and garage slots always on |
| test35 | 10 garage slots and Trade Car |
| test34 | Quick chat with sixteen phrases in four groups, same weather, front and rear ride height, phone Join, Invite, Host and More, friends' messages in the Inbox, unique parts after Caleb, Save in the pause menu |
| test33 | Show hidden races, GPS distance, license plates (yours and friends'), drift angle meter, phone Friends, Nearby and Races pages |
| test32 | Upstream v0.9.4 (NFSU2 Unlimiter, mod folder overlay, half-size motion blur, light trails) with test31 |
| test31 | Press and Hold actions sharing one button, race rings keep the race's own ring, front-end stance and hood fix, horn button nearer the N2O meter, Ride height and Wing rows |
| test30 | Upstream v0.9.3 with Hood off, the round horn button, quick chat under the Bank, chat log and typed messages, Hold/Press on the game's own rows, EU car stand-ins |
| test29 | Quick chat and the top message line restyled |
| test27, test28 | Upstream v0.9.1: every control setting on the game's Controls screens, Horn/Drift/Quick Chat bound by pressing a button, Sticks screen |
| test26 | Title ID `NFSU2REVD` (was `NFSU2VITA`) |
| test11 to test25 | Free roam, races and hosting from free roam, free roam extras, stance, drift HUD, lobby controls, Vita Settings pages, crash reports |

## Credits

- [UG1VITA](https://github.com/NDRWhun/UG1VITA): the Need for Speed Underground port this project grew out of
- [GrapheneCt](https://github.com/GrapheneCt): CapUnlocker
- [Electry](https://github.com/Electry): PSVshell
- [ThirteenAG](https://github.com/ThirteenAG): the WidescreenFixesPack, read as a guide to what a wider picture
  needs fixed; none of its code is used
- [nfsu2-recompiled](https://github.com/codepdbh/nfsu2-recompiled): another recompilation of the same game, read as
  a reference for how the game works; none of its code is used
- [nfsu2-web](https://github.com/th0mk/nfsu2-web) (NFSU2 Revived, MIT): its Winsock layer and virtual LAN
  (`src/lib/winapi/revived`), and its server at nfsu2.xyz, which the Vita plays on;
  [NFSU2-Revived-Android](https://github.com/mininxd/NFSU2-Revived-Android): its switch client, read as a reference

## License

MIT for the port's own code ([LICENSE](LICENSE)); third-party parts: [THIRD_PARTY.md](THIRD_PARTY.md).

Unofficial, non-commercial fan port, not affiliated with or endorsed by Electronic Arts. *Need for Speed* is a
trademark of Electronic Arts. You must own the game.

## Contributions

Pull requests are welcome. Changes to engine behaviour are accepted when their purpose is performance: for example cheaper particles or more aggressive level of detail which only affect visual fidelity. They should be behind a setting, say what they change visually, and come with a before and after measurement on a real Vita.

Integrating existing PC mods is also very welcome and made easier with the modding skill for AI coding agents, [`.claude/skills/modding/SKILL.md`](.claude/skills/modding/SKILL.md), which `AGENTS.md` points to

Changes to core gameplay (handling, AI, career) are out of scope unless there is a very specific reason, e.g a bug that existed even in the PC version. 
