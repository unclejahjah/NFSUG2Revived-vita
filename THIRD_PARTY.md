# Third-party code and licensing

This repository's own code is licensed under the MIT License ([LICENSE](LICENSE)), which covers the port's own
source. The parts below come from other projects and keep their own terms.

## UG1VITA

This project grew out of [UG1VITA](https://github.com/NDRWhun/UG1VITA) by NDRWhun, the PS Vita port of Need for
Speed Underground, and still contains code from it. UG1VITA is MIT licensed; its copyright notice is kept in
[LICENSE](LICENSE) beside this project's own, as that license requires.

## PlayStation Vita illustration

The Vita picture on the Joypad Configuration screen (`src/ug2/diagram_art.h`, made by `images/controls/make_diagrams.py`)
uses "PlayStation Vita illustration.svg" by Tokyoship, <https://commons.wikimedia.org/wiki/File:PlayStation_Vita_illustration.svg>,
licensed [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). Modified: the SONY, PS VITA and PS logos removed, a
game screenshot in its screen and leader lines added. The modified illustration is `images/controls/vita_front_shaded.svg`.

## pefile

`tools/recompiler/disasm/pefile.py` and `tools/recompiler/disasm/ordlookup/`, from the pefile project (Ero Carrera,
version 2018.8.8), MIT License. The license text is in `tools/recompiler/disasm/LICENSE.pefile`.

## Capstone

The recompiler disassembles with Capstone (BSD 3-Clause License), version pinned in
`tools/recompiler/requirements.txt`. It is not part of the repository: pip or `tools/recompiler/bootstrap.py`
installs it into `.pydeps/`.

## LLVM compiler-rt

The optional profile-guided build links compiler-rt's profile runtime (Apache License 2.0 with LLVM Exceptions). It
is not part of the repository: `cmake/pgo-runtime.cmake` downloads it for the compiler's version.

## nfsu2-web (NFSU2 Revived)

`src/lib/winapi/revived/winsock.c`, `net_lan.c`, `net_proto.h`, `lan_vfd.h`, `racenet.h`, `winsock.h`, the free-roam
mod in `src/lib/winapi/revived/roam/` (`roam_game.c`, `roam_core.c`, `roam_core.h`, `roam_plat.h`, `roam_web.c`,
`carsfx.h`, `names.h`, the flag pictures `flags.dat`, and `phrases.h` made from the quick chat list in
`web/src/app/phrases.ts`; `roam_host_win.h` after the PC plugin's) and `extras/scripts/NFSU2FreeRoam.ini` come from
[nfsu2-web](https://github.com/th0mk/nfsu2-web)'s runtime, MIT License (Copyright (c) 2026 th0mk; portions
copyright (c) 2026 Talha Müderrisoğlu), with small changes for the Vita marked `NFSU2_VLAN_BACKEND`. The license
text is in `src/lib/winapi/revived/LICENSE.nfsu2-web`.

## Mbed TLS

The Revived link's TLS is Mbed TLS 3.6.2 (Apache License 2.0). It is not part of the repository:
`cmake/revived.cmake` downloads its release archive and checks its SHA-256 (or uses `NFSU_MBEDTLS`).

## Mozilla CA certificates

`third_party/cacert/cacert.pem` is Mozilla's list of CA certificates, as packaged by certifi 2026.10.18, Mozilla
Public License 2.0 (https://mozilla.org/MPL/2.0/).

## NFSU-XtendedInput

The right stick's car orbit in the garage (the game's own car orbit pad events) and menu navigation kept to the
d-pad and left stick follow the approach of [NFSU-XtendedInput](https://github.com/xan1242/NFSU-XtendedInput) by
xan1242, MIT License, Copyright (c) 2022 Lovro Pleše. The port reimplements the behaviour natively
(`src/ug2/garage_stick.h`, `src/ug2/native/sub_4a5d90.cpp`, `src/ug2/native/sub_571d50.cpp`) and contains none of
its code.

## NFSU2FastTravel

Fast travel from the World Map (`fast_travel`, `src/ug2/fasttravel.cpp`) follows the approach of CrabJournal's
NFSU2FastTravel PC mod for the same v1.2 executable (GNU General Public License v3.0): answering No to the map's GPS
question moves the car to the chosen place. The port reimplements it natively on the translated game.

## FFmpeg

The optional native VP6 movie decoder (`movies=vp6preferred` and `vp6only`) links libavcodec and libavutil from FFmpeg 7.1.2
(https://ffmpeg.org/releases/ffmpeg-7.1.2.tar.xz), under the GNU Lesser General Public License, version 2.1 or later.
The build uses no GPL or nonfree options: `tools/vita/build_ffmpeg_vp6.py` downloads that release, checks its SHA-256,
applies the port's changes to it and builds only the VP6 decoders as a static library. The changes are the patches in
`tools/vita/ffmpeg-patches/` (also under the LGPL 2.1 or later): the coefficients of a frame parsed on a second thread,
Huffman tables kept while their model is unchanged, and a NEON version of one inverse DCT. The port is open source and
built from these scripts, so anyone can rebuild it with their own copy of FFmpeg: replace the library in
`build-ffmpeg-vp6/install` (or point `NFSU_FFMPEG_DIR` at it) and build again; a copy without these patches lacks
`ff_vp56_set_split`, which `src/ug2/vp6native.cpp` calls. FFmpeg's license texts are in its source release.

## Noto Sans

The start-up screen draws its text with the Vita's own system font when the firmware's font library is available,
and otherwise with Noto Sans Regular (Copyright 2022 The Noto Project Authors), SIL Open Font License
1.1. Its Latin glyphs are rasterised by `tools/fonts/make_atlas.py` into `src/ug2/font_atlas.h`; the license text
is in `src/ug2/fonts/OFL.txt`.

## Mods tab descriptions

The start-up screen's Mods tab quotes each feature's description from its mod's readme, credited to the mod's authors:
Extra Options' from the NFSU2 Extra Options readme, by the ExOpts Team, and the Visual Reputation Remover's from its
readme, by thelink2012. Development builds also quote 'Bayview's Best' Car Pack's, by moses.

## mINI

`src/ug2/mini/ini.h` is mINI 0.9.20 (https://github.com/metayeti/mINI) by Danijel Durakovic, MIT License; the license
text is in `src/ug2/mini/LICENSE`. It reads and edits the mods' ini files. It is locally modified to add `//` comments
(comment lines, and trailing comments at `;` or the last ` //`, which a changed value keeps); each change is marked
`NFSU2VITA patch`.

## Mod downloads

The launcher can fetch a mod's files for the Mods tab (`src/launcher/mods_download.cpp`); only the launcher
(eboot.bin) links the code and libraries below, the game links none of them. Archives are read with
[libarchive](https://www.libarchive.org) 3.8.9, BSD 2-Clause License, with liblzma from XZ Utils 5.8.4 (BSD Zero Clause
License) and bzip2 1.0.8 (its own BSD-style license) for 7z and zip compression. Its RAR readers (RAR4 and RAR5) are
libarchive's own BSD 2-Clause code, RAR4 with the public-domain PPMd decoder by Igor Pavlov and Dmitry Shkarin; they
use no unRAR code and add no licence terms. libarchive is not part of the
repository: `tools/vita/build_libarchive.py` downloads that release, checks its SHA-256 and builds only its readers as a
static library. Transfers use libcurl 8.22.0 built with Mbed TLS (curl license), Mbed TLS 3.6.5 (Apache License 2.0),
Zstandard (BSD) and zlib (zlib License). These libraries and liblzma and bzip2 are VitaSDK packages that
`tools/deps.py packages` downloads. The transfer options in `src/launcher/net_curl.cpp` come from the HTTP client of
[PS Vita Alive](https://github.com/VegettoSan/PSVitaAlive) (Copyright (c) 2026 VegettoSan / PS Vita Alive Store
contributors, MIT License). `src/launcher/cacert.pem` is the Mozilla CA bundle as published by the curl project on
5 November 2026 (Mozilla Public License 2.0). The licence texts are in `src/launcher/LICENSES.txt`, which the VPK
carries as `launcher/LICENSES.txt`.

The files are fetched from their hosts when the player asks, or read from a zip the player put in `mods/downloads/`;
none are in the repository or the VPK, and the download pop-ups credit each host:

- EU Car Content: the Peugeot 106 and Vauxhall Corsa car files of the European PC release (Electronic Arts), from the
  "Regional US and EU Cars REUP" upload on nfsmods.xyz, through its MediaFire link
  (`Regional US and EU Cars.zip`). Only the two EU cars are installed; its US cars (Civic, RSX) are the US game's own
  and are never written. The pop-up says "Files from MediaFire, via nfsmods.xyz".
- Development builds only: 'Bayview's Best' Car Pack 2.0.1 by moses ([nfsmods.xyz/mod/5196](https://nfsmods.xyz/mod/5196)),
  from its MediaFire link. The pop-up names moses and "MediaFire, via nfsmods.xyz".

## Nikki and Endscript (Binary 2.8.3)

`src/mods/bayview/binary/` is a C++ port of the parts of [Nikki](https://github.com/MaxHwoy/Nikki) and
[Endscript](https://github.com/SpeedReflect/Endscript) by MaxHwoy (MIT License, at the commits Binary 2.8.3 builds
with) that load and save Need for Speed Underground 2 files and run a Binary endscript, so the launcher writes the
bytes Binary 2.8.3 writes. The notice is in `src/launcher/LICENSES.txt`, shipped as `launcher/LICENSES.txt`. Binary
itself (GPLv3) is not used.

## NFSU2 Extra Options

The EU Car Content feature, which lifts the game's regional car lock, and the other Extra Options settings of the
Mods tab are based on [NFSU2 Extra Options](https://github.com/ExOptsTeam/NFSU2ExOpts) 5.1.0.1340 by the ExOpts Team
(nlgxzef and others), GPLv3, and are switched by that mod's own settings file. The port makes the same changes to the
game's code and data that Extra Options makes (`src/ug2/mods_runtime.cpp`, `MOD_SWITCHES` in
`tools/recompiler/games/ug2.py`, `src/ug2/native/exopts.cpp`, `src/ug2/native/exopts_drift.cpp`), reimplemented from
its behaviour, and contains none of Extra Options' code. The splash screen line it shows and the Mods tab's
descriptions are quoted from the mod.

The always-on fixes in `PATCHES` (`tools/recompiler/games/ug2.py`) follow the behaviour of Extra Options 5.1.0.1340's
DamageFix and MegalowPartsFix, by the ExOpts Team; the patches are the port's own.

## NFSU2 Unlimiter

The always-on car capacity fixes and per-car render settings, the tire mask and LOD A brake changes of its settings
file, and that file's Extra Customization, Disappearing Wheels Fix, Cabin Neon Fix and FNG Fix, which only a mod
package or a hand-placed file sets and the Mods tab does not show (`src/ug2/unlimiter.cpp`, `src/ug2/native/unlimiter.cpp`,
`src/ug2/native/unlimiter_custom.cpp`, the `src/ug2/native/sub_<hex>.cpp` files they name, `src/ug2/mods_runtime.cpp`,
and `PATCHES`, `MOD_SWITCHES` and `NATIVE_OVERRIDES` in `tools/recompiler/games/ug2.py`) follow the behaviour of
[NFSU2 Unlimiter](https://github.com/nlgxzef/NFSU2Unlimiter) 3.1.1.1337 by nlgxzef, whose repository states no licence.
They are reimplemented from its behaviour and contain none of its code; the 170 values of its car slot to unlockable
table (`unlimiter::Unlockables`) are its data. The files it reads (`scripts/NFSU2UnlimiterSettings.ini`,
`scripts/UnlimiterData/<car>.ini`, `_General.ini`, `_RimBrands.ini`, `_FNGFixes.ini`) keep its layout.

## NFSU/NFSU2 Visual Reputation Remover

The Visual Rating Removal feature of the Mods tab is based on the NFSU2 half of
[NFSU/NFSU2 Visual Reputation Remover](https://github.com/thelink2012/novisualrep) 1.1 by thelink2012 (Denilson das
Mercês Amorim, LINK/2012), MIT License, Copyright (c) 2015 Denilson das Mercês Amorim. The port makes the same two
changes to the game's code (`MOD_SWITCHES` and `NATIVE_OVERRIDES` in `tools/recompiler/games/ug2.py`,
`src/ug2/native/novisrep.cpp`, `src/ug2/native/sub_5234c0.cpp`), reimplemented from its behaviour, and contains none of
its code. Its settings file is the port's own, as the mod has none. The Mods tab's description is quoted from the mod's
readme.

## Need for Speed Underground 2

Game code, binaries and assets are the property of Electronic Arts Inc. and its licensors and are not part of this
repository. Users supply their own copy of the game; the code generated from its executable (`src/ug2/generated/`)
is not tracked.
