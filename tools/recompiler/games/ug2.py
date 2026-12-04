"""Need for Speed Underground 2 (SPEED2.EXE 1.2, unpacked): the tables generate.py needs for this executable.

Addresses are this file's (SHA-256 below); codepdbh/nfsu2-recompiled documents the same build.
"""

EXE_NAME = 'SPEED2.EXE'
EXE_SHA256 = 'f9dd86c054878ce6276beb07c1fd61874f7a1e4bf1f241b084c65b73e24168a7'
MODULE = 'ug2'

# The blank-named section: the original base relocation blocks (the directory entry is zeroed). Discovery takes its
# pointer candidates from them.
RELOCATION_SECTION = 0x8f5000

SETJMP = None
LONGJMP_JUMPS = {}

# CRT exits: doexit 0x75d4c0 leaves through a function pointer or ExitProcess.
NO_RETURN = [
    0x75d593,   # exit
    0x75d5a4,   # _exit
    0x75bc7e,   # _amsg_exit (through the exit hook)
    0x75bca3,   # _amsg_exit variant (__crtExitProcess)
]

# Calls that write their return address into its stack slot (the translation leaves it unwritten): their native
# callee runs only for that caller.
RETURN_ADDRESS_SITES = [
    0x581475,   # GameLoop's second debug hook call (0x4022C0): free roam (src/ug2/freeroam.cpp), as NFSU2FreeRoam.asi
    0x6370de, 0x63716b,   # the stock parts' (0x637040) calls of UpdatePartsEnabled: skipped while free roam builds a car
    0x6005db,   # Player::Update's HUD step (0x600590) calling the HUD update 0x4EC5A0: free roam's names over the cars
    0x600595,   # ... and its call of the HUD parts' bits 0x600090: the Bank and the top-left box only when they say something
    0x581891, 0x58194a,   # the race flow step's (0x581820) region compares (strcmp 0x43DC30): the tunnel's map for free roam only
    0x602eea,   # the World Map key's (Player input 0x602BD0) "is there a map?" (0x500B60): none on a race track's map
]

# Guest functions replaced by hand-written native code (native::sub_<address>, src/ug2/native.cpp).
NATIVE_OVERRIDES = [
    0x75bed4,   # _ftol2: st0 to a 64-bit integer, truncating (fistp, corrected toward zero)
    0x75c4d0,   # _chkstk / _alloca_probe: page-probing stack allocation
    0x6f5fc5,   # Cyrix probe (sahf/div/lahf): the translated div keeps the flags, which reads as a Cyrix
    0x75cfd0,   # CRT memcpy: `neg ecx; jmp [ecx*4 + 0x75d268]` reads its table downwards; discovery keeps one entry
    0x760df0,   # CRT memmove: the same code (table 0x761088)
    # Widescreen (src/ug2/widescreen.cpp)
    0x5bf610,   # racing resolution (thiscall; width*, height*): the display size
    0x537480,   # FEng package render (thiscall, package argument): HUD or menu flush
    0x51a5d0,   # FERenderObject draw (thiscall): canvas mapping of the object
    0x5c7ec0,   # projection (thiscall, view): hor+ factors of the player views
    0x5bd4a0,   # draw queue material setup (cdecl; material, packet flags): D3D material or effect vectors
    # Fast travel (src/ug2/fasttravel.cpp), as NFSU2FastTravel on PC
    0x558790,   # dialog (cdecl; ..., yes, no, back, buttons, text): the World Map's GPS question gets the fast-travel No
    0x4e08e0,   # GameWorldMapScreen::NotificationMessage (thiscall; hash, object, p3, p4): No moves the car
    # PS2 button icons (src/ug2/helpicons.cpp, src/ug2/psprompt.cpp)
    0x51c110,   # FE font render (thiscall on the font): the context of its token skips
    0x50bac0,   # "$name$" token skip (cdecl; text, flags): draws or measures the button icon
    0x50bce0,   # line width (thiscall on the font): the context of its token skip
    0x50c080,   # line width with wrapping (thiscall on the font): the context of its token skip
    # PS2 bottom bar (src/ug2/psbar.cpp): the PC help bar fill
    0x54e6e0, 0x54e6a0, 0x54e6b0,   # fill, Show, Hide
    # Port screen table first (src/ug2/ownscreens.cpp)
    0x50b790,   # screen constructor by package hash (cdecl; hash, package, argument)
    0x50b840,   # screen table entry by package hash (cdecl; hash)
    0x570d70,   # chunk register (cdecl; chunk): a replaced package chunk goes in instead (src/ug2/ownscreens.cpp)
    0x5425a0,   # package chunk unload (cdecl; chunk): a replaced package's own chunk is unloaded (src/ug2/ownscreens.cpp)
    # Front touch (src/ug2/padbind.cpp)
    0x50b460,   # FE mouse cursor draw (cdecl; x, y): never drawn
    # NFSU/NFSU2 Visual Reputation Remover 1.1 (src/mods/no_visual_rep/no_visual_rep.h)
    0x5234c0,   # visual rating (thiscall, ret 4; st0): fixed per game stage (src/ug2/native/sub_5234c0.cpp)
    # Forwarding placeholders for the hot-function conversions (src/ug2/native/stubs.cpp, tools/native/placeholders.txt)
    0x5cf420, 0x5bc300, 0x61b670, 0x5bdde0, 0x5c5930, 0x5d6570,
    0x5bc210, 0x4013f0, 0x5bcc30, 0x4905a0, 0x5ceb30, 0x5dd490,
    0x4122c0, 0x5d3330, 0x4198c0, 0x43c2b0, 0x5e72e0, 0x623080,
    0x5764d0, 0x4895e0, 0x441000, 0x5d69b0, 0x5d64d0, 0x5aa480,
    0x5a38e0, 0x440d40, 0x4275e0, 0x401aa0, 0x5d6240, 0x620ae0,
    0x5d6ad0, 0x59bb00, 0x5a8790, 0x5bd140, 0x595040, 0x5114f0,
    0x5dd360, 0x5abdf0,
    # Offload counters: category wrappers (src/ug2/native/sub_61d4b0.cpp, sub_6316d0.cpp, sub_631250.cpp)
    0x61d4b0, 0x6316d0, 0x631250,
    # Motion blur at half size (src/ug2/native/sub_5cc460.cpp)
    0x5cc460,
    # Garage camera orbit with the right stick (src/ug2/native/sub_4a5d90.cpp)
    0x4a5d90,
    # GameLoop's debug hook (empty, ret), called at 0x581470 and 0x581475 between World::DoTimestep and the camera,
    # audio and render: the call at 0x581475 is where the PC's NFSU2FreeRoam.asi runs free roam (src/ug2/freeroam.cpp)
    0x4022c0,
    # ... and the HUD update (0x4EC5A0), whose call at 0x6005DB is where the names over friends' cars are placed
    0x4ec5a0,
    # ... and CarPartDB::NewGetCarPart remembered while free roam builds a friend's car (src/ug2/carpart_cache.cpp)
    0x61b980,   # (0x61BCD0 too, overridden with NFSU2 Unlimiter below: src/ug2/native/sub_61bcd0.cpp asks carpart_cache first)
    # Free roam's car loads timed inside (src/ug2/roam_probe.cpp): SetRideInfo's and CarLoader::Load's callees
    0x413440, 0x5b5350, 0x639ce0, 0x5aec20, 0x63a440, 0x63a360, 0x63a610, 0x63a5a0, 0x5f5010, 0x5f46a0, 0x63ae70, 0x57ef60, 0x63a1b0, 0x637840, 0x633b00, 0x633c30, 0x633b90, 0x57cac0, 0x43cd10,
    # ... one level further in: SetRideInfo's 0x63A5A0 -> 0x638190, and CarLoader::Load's 0x633B90 and 0x57CAC0
    0x638190, 0x631e20, 0x634800, 0x61ff40, 0x615280, 0x636840, 0x6204d0, 0x61fe10, 0x60c280, 0x61f700, 0x48f6a0, 0x61c9d0, 0x61c570, 0x57ca10, 0x579b90, 0x610e00, 0x488f10, 0x48b8b0,
    # ... inside CarLoader::Load's 0x57CA10 (0x57C5B0 and its callees) and 0x488F10's bind of each pack (0x488FF0)
    0x57c5b0, 0x57b5d0, 0x57c4a0, 0x5798f0, 0x440e50, 0x488ff0,
    # ... and 0x488F10's merge of the texture packs' tables, native (src/ug2/texmerge.cpp)
    0x489200,
    # Vita Settings in the game's own screens (src/ug2/menu_entry.cpp): the setups of UI_Main, UI_OptionsMain and
    # UI_Options (thiscall; their constructors call them directly) and the game's text of a label hash (edx)
    0x4aee30, 0x4b6230, 0x4b8470, 0x4ff9d0,
    # ... and the race pause menu's options list, UI_PauseOptions (0x4d9418 calls it directly)
    0x4c4bd0,
    # ... and the Car Shop's Stance entry after Rims in the Body Shop's list (thiscall screen (2 label hashes), ret 8; its
    # one caller is the list's setup 0x545B50): menu_entry.cpp
    0x53a620,
    # Free roam's multiplayer races (src/ug2/mprace_hooks.cpp): UI_Pause's message handler (the race's Quit) and
    # EngageRaceDialog's (the race card's Solo or Multiplayer question)
    0x4c2170, 0x499c00,
    # Free roam's show-off and stance (src/ug2/showoff_hooks.cpp; the car's drawing 0x620AE0 is a placeholder above):
    # the car's lights, the part animation banks thrown away, and EAGL's animation heap (made, an object by size, by kind)
    0x615a10, 0x438140, 0x6e2310, 0x6e2290, 0x6e2240,
    # Free roam's drift mode (src/ug2/showoff_hooks.cpp, drift.c): the drift leaderboard, the style points' drift branch
    # and ShowNiftyDriftyMessage skipped while the switch is ours; the music manager's tick and the in-game mix without it
    0x56ddd0, 0x4c85d0, 0x4ac120, 0x482180, 0x471970,
    # ... and the race's end's new goals for the AI cars, without friends' cars (roam_game.c roam_game_goals): the
    # outrun win crash
    0x42cd60,
    # ... and the hood off (stance_vita.c, src/ug2/showoff_hooks.cpp): the hood's state and how far it is open, while a
    # car with its hood off is drawn
    0x433cd0, 0x434610,
    # The phone's pages of ours (src/ug2/phone_hooks.cpp, phone_vita.c) in the Cingular SMS screen: its constructor,
    # its message list's rebuild and its NotificationMessage
    0x4e1bf0, 0x4cc900, 0x4ccc10, 0x4b2040,
    # Controls in registry.txt (src/ug2/controlslink.cpp): the profile's control load and save
    0x5b9570, 0x5b9420,
    # Customize's bind wait takes the PC pad capture's button, axis and hat (src/ug2/native/sub_5b8460.cpp, sub_5b8250.cpp,
    # sub_5c1720.cpp)
    0x5b8460, 0x5b8250, 0x5c1720,
    # Menu up/down ignore the right stick (src/ug2/native/sub_571d50.cpp)
    0x571d50,
    # Free look (src/ug2/freelook.cpp): chase camera update and look-at matrix
    0x453570, 0x5ba9a0,
    # Medium graphics features: flares, shadow hull, headlight pass, particles
    0x490920, 0x5c5580, 0x60cee0, 0x5bdaa0, 0x48bdf0, 0x492e10,
    0x5c0e10, 0x4881d0, 0x5bb430, 0x61e700,
    # Medium helpers: shadow outline buffer, vector/box helpers, flare and car-render callees, post/fog
    0x5be130, 0x5be0f0, 0x487210, 0x487270, 0x43d610, 0x5bc450, 0x5c7470, 0x5dbb00,
    0x5bc4a0, 0x5ba8b0, 0x5be060, 0x5bdfe0, 0x5be180, 0x401650, 0x5aad20, 0x43d0c0,
    # Animation: scene node hierarchy, matrix multiply wrapper, object update, pose build, keyframe sampling, time index
    0x60bb10, 0x43c990, 0x4316b0, 0x6e3b10, 0x6e5570, 0x6e4900, 0x6e82d0, 0x6e9780,
    # Car physics: drivetrain (src/ug2/native/sub_594300.cpp)
    0x594300, 0x594840, 0x594a30, 0x594da0,
    # Car physics: one wheel's contact and tyre forces (src/ug2/native/sub_5a8280.cpp, sub_59d600.cpp)
    0x5a8280, 0x59d600,
    # Car physics: shape bounds and vector helpers (src/ug2/native/sub_5a19f0.cpp, sub_43d1e0.cpp, sub_43c570.cpp)
    0x5a19f0, 0x43d1e0, 0x43c570,
    # D3DX (include/winapi/d3dx9.h): native effects without the guest effect compiler or shader objects
    0x640aac,   # D3DXCreateEffectPool(ppPool), ret 4
    0x640c02,   # D3DXCreateEffectFromResourceA(device, module, name, defines, include, flags, pool, ppEffect, ppErrors)
    0x63cedb,   # D3DXMatrixMultiply(out, a, b): jmp [0x803e74], the PSGP stub
    0x63d12c,   # D3DXMatrixTranspose(out, m): jmp [0x803f00], the PSGP stub
    # EA SND mixer outside the execution lock (src/ug2/audio_mixer.cpp)
    0x725c8e,   # render loop (&output pointer, frames)
    0x729574,   # voice render (&output pointer, frames)
    0x721e13,   # SND tick
    0x721de6,   # millisecond callbacks
    0x72382f,   # stream notifications
    0x72c360,   # mix kernel (x87)
    0x72c480,   # convert kernel (x87)
    0x733700,   # linear resampler, mono (x87)
    0x734bf4,   # EA-XA decoder (x87)
    0x72cac7,   # output module, float to 16-bit
    0x7216c6,   # SND output rate (device, rate): audio_mix_rate
    # Voice render outside the SND mutex (src/ug2/audio_split.cpp): voice end, and the SND functions other threads wait
    # in while that render runs: voices, streams, aux effects, SND heap frees
    0x7292ac,
    0x728df9, 0x728f75, 0x728fd2, 0x72905d, 0x729087, 0x7290af, 0x72d3cb, 0x72d3ec, 0x72d4ac, 0x72d548, 0x72d8e9,
    0x723138, 0x7231d4, 0x723515, 0x723608, 0x723649, 0x72366a, 0x723699, 0x7237ef, 0x72387b, 0x72c31e,
    0x722442, 0x727a12, 0x7279d6,
    0x72653c, 0x7268bf, 0x726cee, 0x726db3,
    0x724894,
    # Audio bank load and unload: bank-code lookups are cached between them (src/ug2/bankcode.cpp)
    0x7212e5,   # bank loader
    0x7211ab,   # bank unload
    # Hitch log timing (src/ug2/hitch.cpp)
    0x574670,   # decompression dispatcher (cdecl; source, destination)
    0x5ce170,   # texture creation of a texture record (thiscall)
    # Draw flush helpers: group begin virtuals, skinning palette upload, texture lookup (src/ug2/native/sub_5bc6f0.cpp ...)
    0x5bc6f0, 0x5bc7b0, 0x5bc890, 0x5bcad0, 0x5bcb10, 0x5bdcd0, 0x4901d0,
    # Unloads that wait for pending draw flushes (src/ug2/native/load_hooks.cpp): chunk unload, solid unload,
    # texture pack unload, streamed texture unload
    0x577b10, 0x493f20, 0x494dd0, 0x494b10,
    # Movie frame conversion, YV12 to 32-bit pixels (cdecl; src/ug2/native/sub_700150.cpp)
    0x700150,
    # NFSU2 Unlimiter 3.1.1.1337 [Car capacity]: LoaderPerformanceConfigChunk, then its fill-up (src/ug2/native/sub_599440.cpp)
    0x599440,
    # NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization (src/ug2/native/sub_<hex>.cpp): CustomizeNeonMenu::Setup,
    # IceSelectionScreen::Setup, ChooseRimBrand::Setup, IsRimAvailable, RimsBrowser::RefreshHeader,
    # ChooseDecalCategory::Setup, CarCustomizeManager::GetLayoutPart, GetPartsList, ChoosePaintScreen::ScrollPaintTypes,
    # RideInfo::SetPart, RideInfo::UpdatePartsEnabled, RidePhysicsInfo::RebuildPhysicsInfo
    0x548010, 0x5593e0, 0x546520, 0x539b70, 0x5468a0, 0x5469f0, 0x521940, 0x5449c0, 0x55d0d0, 0x631d20, 0x61bcd0,
    0x5b4dc0,
    # nfsu2.xyz's same weather for everyone in free roam (nfsu2-web overrides.c): the rain at a place reads a shared
    # clock (src/ug2/native/sub_61e380.cpp)
    0x61e380,
    # nfsu2.xyz's unique parts in every car's shops after Caleb (nfsu2-web uniques.c): the shops' career check of a part
    # (src/ug2/careerxyz.cpp)
    0x515500,
    # nfsu2.xyz's Race again (src/ug2/careerxyz.cpp): the career's refresh of the open races, StartRace, the movie after
    # a race, a race card's No
    0x527d30, 0x541160, 0x513a50, 0x5138f0,
    # nfsu2.xyz's 10 garage slots and Trade Car (nfsu2-web garage.c, src/ug2/garage.cpp): the cars' finds, walk and count,
    # the race setups, new profile/career/slots, the stages, the profile's payload, its "anything to save?", the cars'
    # and the profile's loads, the shop's buys, the help bar's button text, UI_CareerCarSelect's messages
    0x503510, 0x503680, 0x5035c0, 0x5162d0, 0x534850, 0x525ed0, 0x526970, 0x53feb0, 0x52a5d0, 0x516480, 0x532830,
    0x551320, 0x532cf0, 0x52a280, 0x52a4c0, 0x516850, 0x5344d0, 0x547570, 0x52d330, 0x4dfc50,
    # nfsu2.xyz's hidden vinyl category after Sponsor (nfsu2-web vinylcat.c, src/ug2/native/sub_545920.cpp): the shop's
    # category add
    0x545920,
    # nfsu2.xyz's Bank and top-left box only when they say something (nfsu2-web hudbank.c, src/ug2/native/sub_600090.cpp):
    # the HUD parts' bits
    0x600090,
    # nfsu2.xyz's Art Factory 28-34 (nfsu2-web vinylpacks.c, src/ug2/native/sub_636be0.cpp): the car part database's loader
    0x636be0,
    # the Open Construction Tunnel's map in free roam only (src/ug2/native/sub_43dc30.cpp): strcmp, from the race flow
    # step's region compares
    0x43dc30,
    # nfsu2.xyz's Tracks, free roam on the race tracks' maps (nfsu2-web travel.c, src/lib/winapi/revived/roam/travel_vita.c):
    # free roam's setup (src/ug2/native/sub_540780.cpp), the career's "is there a map?" (sub_500b60.cpp) and the outrun
    # challengers' "an outrun due?" (sub_41ace0.cpp)
    0x540780, 0x500b60, 0x41ace0,
]

# Calls emitted inline with generate.py --inline-ftol2 (codegen/control.py INLINE): address -> helper.
INLINE_HELPERS = {
    0x75bed4: 'ftol2',
}

# Native overrides that never run guest code, wait or set cpu.terminate (generate.py --pure-natives).
PURE_NATIVES = [
    0x75bed4,   # _ftol2
    0x75c4d0,   # _chkstk
    0x6f5fc5,   # Cyrix probe
    0x75cfd0,   # memcpy
    0x760df0,   # memmove
]

# Function entries discovery misses. Audio bank library table 0x817FE0: the data-pointer scan reads these entries as
# 16-bit pairs.
EXTRA_ENTRIES = [0x7201c2, 0x7201fe, 0x72023c, 0x72025f, 0x7202fb, 0x720376, 0x7203bd]

# Fixed patches, always applied. Widescreen: slots past .rdata (zero bytes inside its raw size) written by widescreen.cpp:
# 0x7E7FE0 2D x scale, 0x7E7FE4 2D x offset, 0x7E7FE8 controls picture width, 0x7E7FEC / 0x7E7FF0 projection.
PATCHES = [
    # 2D polygon 0x5C5020 and line quads 0x50DCD0: x scale [0x79AC10] (1/320) -> [0x7E7FE0]
    (0x50dd10, '10ac7900', 'e07f7e00'),
    (0x50dd36, '10ac7900', 'e07f7e00'),
    (0x50dd84, '10ac7900', 'e07f7e00'),
    (0x5c507c, '10ac7900', 'e07f7e00'),
    (0x5c50bb, '10ac7900', 'e07f7e00'),
    (0x5c5134, '10ac7900', 'e07f7e00'),
    (0x5c51ad, '10ac7900', 'e07f7e00'),
    # and their x offset [0x784250] (1.0) -> [0x7E7FE4]
    (0x50dd52, '50427800', 'e47f7e00'),
    (0x50dd8c, '50427800', 'e47f7e00'),
    (0x5c5082, '50427800', 'e47f7e00'),
    (0x5c50ce, '50427800', 'e47f7e00'),
    (0x5c5147, '50427800', 'e47f7e00'),
    (0x5c51c0, '50427800', 'e47f7e00'),
    # Cutscene letterbox bars 0x5CBDC0: canvas x 0..640 -> -320..960 (past both screen edges up to 8:3)
    (0x5cbe71, '00000000', '0000a0c3'),
    (0x5cbeb1, '00000000', '0000a0c3'),
    (0x5cbee5, '00000000', '0000a0c3'),
    (0x5cbf1d, '00000000', '0000a0c3'),
    (0x5cbe89, '00002044', '00007044'),
    (0x5cbea1, '00002044', '00007044'),
    (0x5cbef5, '00002044', '00007044'),
    (0x5cbf05, '00002044', '00007044'),
    # Alpha-clear, fade and flash quad 0x5C7140 (through 0x5C5020): canvas x 0..640 -> -320..960
    (0x5c725a, '00000000', '0000a0c3'),
    (0x5c728a, '00000000', '0000a0c3'),
    (0x5c726a, '00002044', '00007044'),
    (0x5c727a, '00002044', '00007044'),
    # Controls picture 0x5C3120: its width follows [0x7E7FE8] (4:3 width) instead of the screen width [0x870980]
    (0x5c315e, '80098700', 'e87f7e00'),
    # Projection 0x5C7EC0: x scale 1/tan -> [0x7E7FEC]/tan, vertical half angle factor 0.5 -> [0x7E7FF0]
    (0x5c7fea, '50427800', 'ec7f7e00'),
    (0x5c7ffc, '60427800', 'f07f7e00'),
    # ExtraOptions 5.1.0.1340 [Fixes] DamageFix: Collision::CheckForWildCollision jne -> jmp, as test al, al; jne ->
    # cmp al, al; je (always taken; 0x59FC27 sets the flags first): a jmp would split the function at 0x59FC1E
    (0x59fc11, '84c07509', '38c07409'),
    # ExtraOptions 5.1.0.1340 [Fixes] MegalowPartsFix: GetAmbientZone stores zone 0x1A (MegalowPartsFixCodeCave);
    # ecx is 0 here, so cl = 1 makes the lea give 0x1A with the same store and flags
    (0x46b3f5, '0f95c1', 'b10190'),
    # ExtraOptions 5.1.0.1340 [Fixes] MegalowPartsFix: the Megalow shop zone check never matches
    # (LoadingTips::CalcGameTipToSee 0x4C4D40, 0x5243D0, 0x530400, 0x5415E0, 0x556E60, 0x562790)
    (0x4c4d87, 'd0d0c87f', 'ffffffff'),
    (0x52442a, 'd0d0c87f', 'ffffffff'),
    (0x53043a, 'd0d0c87f', 'ffffffff'),
    (0x54163b, 'd0d0c87f', 'ffffffff'),
    (0x556f1d, 'd0d0c87f', 'ffffffff'),
    (0x5627bd, 'd0d0c87f', 'ffffffff'),
    # NFSU2 Unlimiter 3.1.1.1337 [Car capacity] performance config: the table pair 0x86B0C8/0x86B0CC (46 entries of 8
    # bytes) moves to 512 ints at 0x7E7400 (zero bytes past .rdata, src/ug2/unlimiter.h): LoaderPerformanceConfigChunk
    # 0x599440, GetMinMaxPerformanceMeasure 0x59A450, RidePhysicsInfo::GetPerformanceMeasure and MatchPerformance
    (0x59945d, 'ccb08600', '04747e00'),
    (0x59a457, 'ccb08600', '04747e00'),
    (0x59a460, 'ccb08600', '04747e00'),
    (0x5b69cf, 'ccb08600', '04747e00'),
    (0x5b6b41, 'ccb08600', '04747e00'),
    (0x5b6ba8, 'ccb08600', '04747e00'),
    (0x59a46e, 'c8b08600', '00747e00'),
    (0x5b6b33, 'c8b08600', '00747e00'),
    (0x5b6b99, 'c8b08600', '00747e00'),
    # and the loader's end bound 0x86B23C -> int 511 of the table (255 entries)
    (0x59946e, '3cb28600', 'fc7b7e00'),
]
THREAD_SEGMENTS = []

# Mod switches, generated both ways and picked at run time by a flag (src/ug2/mods_runtime.cpp, disasm/modswitch.py):
# address, original bytes, the mod's bytes, flag[, 'value' | 'call NAME REG...'].
MOD_SWITCHES = [
    # NFSU/NFSU2 Visual Reputation Remover 1.1 [NFSU2] RemoveVisualRep: customization screen step 0x557EC0, NOP run 0x557EDE-0x557EEF:
    # the five pushes stay, the call of 0x555D00 (ret 0x14, which pops them) becomes a native that pops them
    (0x557eeb, 'e810deffff', None, 'modrt::visualRepRemoved', 'call native::visualRepMeter edx reads edx'),
    # ExtraOptions 5.1.0.1340 [LapControllers] Minimum, Maximum: TONumLaps::Act (0x4B3D60) wrap limits
    (0x4b3d82, '01', '00', 'modrt::exoLapLimits', 'value'),
    (0x4b3d86, '0a', '7f', 'modrt::exoLapLimits', 'value'),
    (0x4b3d97, '0a', '7f', 'modrt::exoLapLimits', 'value'),
    (0x4b3d9b, '01', '00', 'modrt::exoLapLimits', 'value'),
    # ExtraOptions 5.1.0.1340 [LapControllers] Minimum, Maximum: LAN lap limits (0x4B3E40, 0x4B3F10)
    (0x4b3e7a, '02', '00', 'modrt::exoLapLimits', 'value'),
    (0x4b3e9e, '04', '00', 'modrt::exoLapLimits', 'value'),
    (0x4b3ee4, '04', '00', 'modrt::exoLapLimits', 'value'),
    (0x4b3f30, '0a', '7f', 'modrt::exoLapLimits', 'value'),
    (0x4b3f41, '0a', '7f', 'modrt::exoLapLimits', 'value'),
    # ExtraOptions 5.1.0.1340 [Drift] ShowWithoutMultiplying: 0x4AB780 setne al -> mov al, 1
    (0x4ab792, '0f95c0', 'b00190', 'modrt::exoDriftAxB'),
    # ExtraOptions 5.1.0.1340 [Drift] PlusSign: 0x4AB780 jne -> je
    (0x4ab7db, '75', '74', 'modrt::exoDriftPlus'),
    # ExtraOptions 5.1.0.1340 [Drift] HideNiftyDriftMessages: FEngHud::ShowNiftyDriftyMessage je -> jmp
    (0x4ac136, '74', 'eb', 'modrt::exoDriftNifty'),
    # ExtraOptions 5.1.0.1340 [Drift] MaximumMultiplier: 0x56CB50 threshold rows of 8 from 0x925000, level limit
    (0x56cc98, '8f', 'cf', 'modrt::exoDriftLevels'),
    (0x56cc9c, '84da79', '005092', 'modrt::exoDriftLevels'),
    (0x56cc58, '05', '05', 'modrt::exoDriftLevels', 'value'),
    (0x56cc90, '05', '05', 'modrt::exoDriftLevels', 'value'),
    # ExtraOptions 5.1.0.1340 [Menu] ShowOutrun: UIQRModeSelect::Setup jne -> NOPs
    (0x4b2f3e, '754a', '9090', 'modrt::exoShowOutrun'),
    # ExtraOptions 5.1.0.1340 [Menu] ShowSubs: PSAMovieScreen, InGamePlayMovie jcc -> NOPs
    (0x4a8ba0, '7410', '9090', 'modrt::exoShowSubs'),
    (0x553a65, '750e', '9090', 'modrt::exoShowSubs'),
    (0x55b061, '740c', '9090', 'modrt::exoShowSubs'),
    # ExtraOptions 5.1.0.1340 [Menu] AnyTrackInAnyRaceMode: BuildPresetTrackList calls UIQRTrackSelect_IsAvailable
    (0x4cdef5, 'e8c6a8fcff', None, 'modrt::exoAnyTrack', 'call native::exoptsTrackAvailable eax'),
    # ExtraOptions 5.1.0.1340 [Menu] FreeRunTrackSelect, OutrunTrackSelect: 0x4B2A80, SetupOutrun jcc -> NOPs
    (0x4b2ae3, '7405', '9090', 'modrt::exoFreeRunSelect'),
    (0x4b2aa0, '7405', '9090', 'modrt::exoOutrunSelect'),
    (0x5268f8, '740b', '9090', 'modrt::exoOutrunSelect'),
    # ExtraOptions 5.1.0.1340 [Menu] ShowSpecialVinyls: the cave at 0x54625C follows this last category call
    (0x546257, 'e8c4f6ffff', None, 'modrt::exoVinyls', 'call native::exoptsVinylCategories eax ecx edx'),
    # ExtraOptions 5.1.0.1340 [Gameplay] EnableHiddenCameraModes: PlayerSettings::ScrollDriveCam 5 camera modes
    (0x50254e, '03000000', '05000000', 'modrt::exoCameras'),
    (0x502575, '04000000', '05000000', 'modrt::exoCameras'),
    # ExtraOptions 5.1.0.1340 [Gameplay] EnableHiddenCameraModes: the six calls of GetPOVTypeFromPlayerCamera (0x502500,
    # which the mod jumps away from; no data points at it)
    (0x5ea7e5, 'e8167df1ff', None, 'modrt::exoCameras', 'call native::exoptsPovType eax'),
    (0x5eb40e, 'e8ed70f1ff', None, 'modrt::exoCameras', 'call native::exoptsPovType eax'),
    (0x5f2a9f, 'e85cfaf0ff', None, 'modrt::exoCameras', 'call native::exoptsPovType eax'),
    (0x5f2fd0, 'e82bf5f0ff', None, 'modrt::exoCameras', 'call native::exoptsPovType eax'),
    (0x5f3267, 'e894f2f0ff', None, 'modrt::exoCameras', 'call native::exoptsPovType eax'),
    (0x5ffe39, 'e8c226f0ff', None, 'modrt::exoCameras', 'call native::exoptsPovType eax'),
    # ExtraOptions 5.1.0.1340 [Gameplay] RemoveRaceBarriers: the calls of 0x578060, its cave at 0x578070 run first
    (0x5782c0, 'e89bfdffff', None, 'modrt::exoRaceBarriers', 'call native::exoptsRaceBarriers eax ecx edx'),
    (0x57a689, 'e8d2d9ffff', None, 'modrt::exoRaceBarriers', 'call native::exoptsRaceBarriers eax ecx edx'),
    # ExtraOptions 5.1.0.1340 [Drift] MaximumMultiplier: the three calls of DriftManager::BuildLeaderBoard (0x56D850),
    # with the cave at 0x56DB51 when the factor is not 1
    (0x5f7b3f, 'e80c5df7ff', None, 'modrt::exoDriftFactor', 'call native::exoptsDriftBoard eax ecx edx'),
    (0x5f94c7, 'e88443f7ff', None, 'modrt::exoDriftFactor', 'call native::exoptsDriftBoard eax ecx edx'),
    (0x6052f8, 'e85385f6ff', None, 'modrt::exoDriftFactor', 'call native::exoptsDriftBoard eax ecx edx'),
    # ExtraOptions 5.1.0.1340 [Gameplay] NeonBrightness: CarRenderInfo::RenderNeon brightness 1.0 -> the ini value
    (0x60d8d0, '0000803f', '0000803f', 'modrt::exoNeon', 'value'),
    # ExtraOptions 5.1.0.1340 [Gameplay] ShowPercentOn1LapRaces: LapCounter::Update lap count, cmp al, 1; jne
    (0x4aa27f, 'b4', 'bc', 'modrt::exoLapPercent'),
    (0x4aa283, '85c00f84', '3c010f85', 'modrt::exoLapPercent'),
    # ExtraOptions 5.1.0.1340 [Gameplay] StartingCash: the cave at 0x53290D stores the cash this call returns
    (0x532908, 'e883370400', None, 'modrt::exoStartingCash', 'call native::exoptsStartingCash eax ecx'),
    # ExtraOptions 5.1.0.1340 [Gameplay] UnlockAllThings: CarCustomizeManager::GetPartUnlockFilter jne -> NOPs
    (0x50f0d8, '7516', '9090', 'modrt::exoUnlockAll'),
    # Built-in Headlights action (src/ug2/headlights.cpp): the brightness immediate of 0x61594C, which a press rewrites
    (0x615950, '0000803f', '0000803f', 'headlights::on', 'value'),
    # NFSU2 Unlimiter 3.1.1.1337 [Car capacity] (src/ug2/unlimiter.cpp), always on: LoaderCarInfo's cave at 0x636BF7 runs
    # at the loop's first call of 0x4022C0 (ret), before its first bound check; the cave at 0x636D6C at the part loop's
    # first call of 0x4FE110
    (0x636c17, 'e8a4b6dcff', None, 'unlimiter::on', 'call native::unlimiterCarInfo'),
    (0x636e3f, 'e8cc72ecff', None, 'unlimiter::on', 'call native::unlimiterParts eax ecx edx'),
    # CarArraySize: StreamingTrafficCarManager::Init, FEPlayerCarDB::DefaultStockCars, DebugCarCustomizeScreen, 0x6091D0,
    # 0x6097D0, LoaderCarInfo
    (0x41ab83, 'e0890100', 'e0890100', 'unlimiter::on', 'value'),
    (0x5165bc, 'e0890100', 'e0890100', 'unlimiter::on', 'value'),
    (0x5207b3, 'e0890100', 'e0890100', 'unlimiter::on', 'value'),
    (0x609348, 'e0890100', 'e0890100', 'unlimiter::on', 'value'),
    (0x6099b1, 'e0890100', 'e0890100', 'unlimiter::on', 'value'),
    (0x636c24, 'e0890100', 'e0890100', 'unlimiter::on', 'value'),
    # CarCount: IceSelectionScreen::Setup, 0x5EFAC0, GetCarTypeInfoFromHash, CarLoader::LoadAllPartsAnims,
    # RideInfo::FillWithPreset, UICareerCarLot::BuildCarList
    (0x5596cb, '2e', '2e', 'unlimiter::on', 'value'),
    (0x5efc5a, '2e', '2e', 'unlimiter::on', 'value'),
    (0x610150, '2e', '2e', 'unlimiter::on', 'value'),
    (0x61c671, '2e', '2e', 'unlimiter::on', 'value'),
    (0x6372b4, '2e', '2e', 'unlimiter::on', 'value'),
    (0x513d1d, '2e', '2e', 'unlimiter::on', 'value'),
    # PickRandomCarsOfSomeSort 0x4FEAF0: the car list's length (Extra Options' EU Car Content writes 0x1C into its guest
    # byte first, as on the PC with both mods) and its two lists, then the SUV list's length and list
    (0x4feb9d, '1a000000', '1a000000', 'unlimiter::on', 'value'),
    (0x4feba2, 'a46d7f00', 'a46d7f00', 'unlimiter::on', 'value'),
    (0x4feba9, 'c06d7f00', 'c06d7f00', 'unlimiter::on', 'value'),
    (0x4febdb, '03000000', '03000000', 'unlimiter::on', 'value'),
    (0x4febe0, 'dc6d7f00', 'dc6d7f00', 'unlimiter::on', 'value'),
    # 0x529D20 (unlocked at boot in quick race): the two lists' starts and ends
    (0x529d22, '087c7f00', '087c7f00', 'unlimiter::on', 'value'),
    (0x529d2e, '287c7f00', '287c7f00', 'unlimiter::on', 'value'),
    (0x529d3b, '287c7f00', '287c7f00', 'unlimiter::on', 'value'),
    (0x529d48, '487c7f00', '487c7f00', 'unlimiter::on', 'value'),
    # 0x5F0320: the part count, above 16000 parts
    (0x5f04a4, '803e0000', '803e0000', 'unlimiter::on', 'value'),
    # UICareerCarLot::BuildCarList 0x513C50 (its one caller): more than 46 cars would overflow its 46-byte stack array
    (0x4dfa1c, 'e82f420300', None, 'unlimiter::on', 'call native::unlimiterCarLot eax ecx edx'),
    # NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] (src/ug2/native/unlimiter.cpp), always on: the per-car ini's value, the
    # game's by default. HasSunroof 0x60C850 (the mod jumps away at 0x60C854; this is its one caller),
    # ShowTrunkUnderInFE 0x60C8F0 (MakeCALL), RemoveCentreBrakeWithCustomSpoiler 0x60C8A0 (its cave replaces the call
    # and the same branch follows; eax is dead at both targets)
    (0x623155, 'e8f696feff', None, 'unlimiter::on', 'call native::unlimiterHasSunroof eax'),
    (0x62331b, 'e8d095feff', None, 'unlimiter::on', 'call native::unlimiterShowTrunkUnder eax'),
    (0x623479, 'e87294feff', None, 'unlimiter::on', 'call native::unlimiterShowTrunkUnder eax'),
    (0x615817, 'e88470ffff', None, 'unlimiter::on', 'call native::unlimiterRemoveCentreBrake eax'),
    # NFSU2 Unlimiter 3.1.1.1337 [CarRenderInfo] LinkLicensePlateToTrunk: the switch on the car type at 0x6253ED (ja and
    # the jump table) becomes LinkLicensePlateToTrunkCodeCave; ecx, which the table load writes, is dead at both targets
    (0x6253ed, '0f870b0600000fb688bc0d6300ff248db40d6300', None, 'unlimiter::on',
     'cave native::unlimiterLinkLicensePlate to 0x6259fe'),
    # NFSU2 Unlimiter 3.1.1.1337 [Car capacity] ComputeMiscStats: deviation (performance only): the added cars read past
    # the 46-entry 0-60 and 0-100 factor tables; the loop's not-done path exits as its 999,999th step would
    (0x5b0981, '32c0', None, 'unlimiter::miscStatsExit', 'cave native::unlimiterMiscStatsLoop nostack eax edx to 0x5b0994'),
    # NFSU2 Unlimiter 3.1.1.1337 [Fixes] CabinNeonFix: CarRenderInfo::Render's caves at 0x6227C8 (jle) and 0x622BD9
    (0x6227c8, '0f8e61050000', None, 'modrt::unlCabinNeon', 'cave native::unlimiterCabinNeonCheck eax ecx to 0x622d2f'),
    (0x622bd9, '8b8424ec000000', None, 'modrt::unlCabinNeon', 'cave native::unlimiterCabinNeonColour eax ecx edx'),
    # NFSU2 Unlimiter 3.1.1.1337 [Main] EnableExtraCustomization (src/ug2/native/unlimiter_custom.cpp): body shop
    # categories (PartSelectionScreen::Setup's call of 0x545B50), widebody warning slots (0x566B7A)
    (0x54fafb, 'e85060ffff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterBodyShop eax ecx edx'),
    (0x566b7a, '83ff01740e83ff02740983ff0b0f8583000000', None, 'modrt::unlExtraCustomization', 'cave native::unlimiterWidebodyWarning to 0x566c10'),
    # Paint: ChoosePaintScreen::Setup's category list, NotificationMessage's CanPaintThisPart, GetPaintBrandHashFromCarSlotId's
    # case byte 0x50F625 (its table dispatch), StartBrowsingPaints' and StopBrowsingPaints' trunk animation caves,
    # NotificationMessage's jump table entry 0x563C4C (its dispatch), its paint type checks NOPed, the arrows' case bytes
    # 0x55CE85/88/89 (their table dispatch); the StartBrowsingPaints and StopBrowsingPaints natives touch no stack slot
    (0x563c64, 'e8e780fdff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterPaintCategories eax ecx edx'),
    (0x5635c5, 'e846bdfaff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterCanPaintPart eax ecx edx'),
    (0x50f5bc, '0fb6801cf65000ff248500f65000', None, 'modrt::unlExtraCustomization',
     'cave native::unlimiterPaintBrandCase eax to 0x50f5d2 0x50f5da 0x50f5e2 0x50f5ea 0x50f5f2 0x50f5fa'),
    (0x55ccbe, '83ff44c74628fe85444ec68688010000017534', None, 'modrt::unlExtraCustomization',
     'cave native::unlimiterStartBrowsingPaints nostack eax ecx edx to 0x55cd05 0x55cd11 0x55ccfc'),
    (0x55ceb0, '83f8447534', None, 'modrt::unlExtraCustomization', 'cave native::unlimiterStopBrowsingPaints nostack eax ecx edx to 0x55cee9 0x55cef5 0x55cee0'),
    (0x5635fb, 'ff24853c3c5600', None, 'modrt::unlExtraCustomization',
     'cave native::unlimiterCantPaintCase ebx to 0x56360c 0x5636cd 0x5636c8 0x56368c 0x563650'),
    (0x563a6e, '3d07abda0274123d527a4303740b3d337579030f85ae010000', '90' * 25, 'modrt::unlExtraCustomization'),
    (0x55cd4f, '774f0fb69080ce5500ff249578ce5500', None, 'modrt::unlExtraCustomization', 'cave native::unlimiterPaintArrowsCase nostack edx to 0x55cda0'),
    # Stock gauges reinstallable (0x564154 NOPs, 0x5641A8 jmp)
    (0x564154, '742a', '9090', 'modrt::unlExtraCustomization'),
    (0x5641a8, '74', 'eb', 'modrt::unlExtraCustomization'),
    # Engine textures in the world (TrackLoader::LoadHandler mov eax, [0x89E7B0] -> mov eax, 0; CarRenderInfo::Render
    # 1.0), trunk contents
    # visible (0.7, jmp), door panels with closed doors (mov dl, 1)
    (0x57f6bf, 'a1b0e78900', 'b800000000', 'modrt::unlExtraCustomization'),
    (0x620bc9, '00000000', '0000803f', 'modrt::unlExtraCustomization'),
    (0x620c02, '00000000', '3333333f', 'modrt::unlExtraCustomization'),
    (0x630c27, '74', 'eb', 'modrt::unlExtraCustomization'),
    (0x620c32, '0f94c2', 'b20190', 'modrt::unlExtraCustomization'),
    # MapCarPartToUnlockable's table: MapCarSlotToUnlockable in the guest block (src/ug2/unlimiter.cpp)
    (0x501f18, '307d8300', '307d8300', 'modrt::unlExtraCustomization', 'value'),
    # FindPartCameraInfo's two callers, UpdateWheelYRenderOffset's caller, RenderNeon's two callers, ShowEngineAttrCodeCave
    (0x4a55f7, 'e814ffffff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterPartCameraInfo eax ecx edx'),
    (0x4a5bf7, 'e814f9ffff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterPartCameraInfo eax ecx edx'),
    (0x639091, 'e87a6dfeff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterWheelOffsets eax ecx edx'),
    (0x61acd0, 'e83badffff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterRenderNeon eax ecx edx'),
    (0x61b26e, 'e89da7ffff', None, 'modrt::unlExtraCustomization', 'call native::unlimiterRenderNeon eax ecx edx'),
    (0x6304c4, '8b84240c030000', None, 'modrt::unlExtraCustomization', 'cave native::unlimiterShowEngine eax esi'),
    # NFSU2 Unlimiter 3.1.1.1337 [Fixes] FNGFix: FEPackageReader::Load's call of FEPackage::Startup, then the clones
    (0x5557d4, 'e8975bfdff', None, 'modrt::unlFngFix', 'call native::unlimiterFngFix eax ecx edx'),
    # NFSU2 Unlimiter 3.1.1.1337 [Fixes] DisappearingWheelsFix: CarPartCuller::CullParts 0x60C320, every cull zone drawn
    (0x60c5a9, '00', '01', 'modrt::unlWheelsFix'),
    # NFSU2 Unlimiter 3.1.1.1337 [Init] Disable Tire Mask Rendering: 0x623080's jne 0x62DF66 -> jmp 0x62DF66; nop
    (0x62deb9, '0f85a7000000', 'e9a800000090', 'modrt::unlNoTireMask'),
    # NFSU2 Unlimiter 3.1.1.1337 [Init] Render LOD A brakes in game world: sete cl -> xor cl, cl; nop (ecx is 0 there)
    (0x62e01d, '0f94c1', '30c990', 'modrt::unlLodABrakes'),
    # NFSU2 Unlimiter 3.1.1.1337 [Misc] ExpandMemoryPools: ePolySlotPool 0x64000 -> 0xFA000 bytes (0x48CD60)
    (0x48cd62, '00400600', '00a00f00', 'modrt::unlExpandPools'),
    (0x48cd6c, '00400600', '00a00f00', 'modrt::unlExpandPools'),
    (0x48cd91, '00400600', '00a00f00', 'modrt::unlExpandPools'),
    (0x48cda2, '00400600', '00a00f00', 'modrt::unlExpandPools'),
]

# Net x87 pushes of functions the depth analysis cannot follow.
FPU_DELTAS = {
    0x75ca0d: 0,    # CRT pow core (_CIpow 0x75c9b0): fnsave 0x75cb1d / frstor 0x75cb29 restore the depth they save
}

# Functions that save the caller's flags on entry (pushfd) and restore them before returning (popfd).
FLAGS_PRESERVED = [
    0x6f5f8e,   # CPUID support probe: pushfd at entry, popfd at 0x6f5fa7 before ret
]

# Entries that no indirect call reaches although a data dword points at them: no base relocation covers the dword.
NOT_INDIRECT = [
    0x409000,   # relocation block header at 0x923548 (page RVA 0x409000)
    0x412000,   # relocation block header at 0x923718 (page RVA 0x412000)
    0x470066,   # 16-bit values at 0x7cfb54
    0x591a37,   # packed values at 0x7f01d0
    0x64252f,   # '/%d' of format strings at 0x7949b9, 0x795302, 0x797d4c; return address of the call at 0x64252a
]

# Targets of indirect jumps whose callers read flags (site -> entries).
JUMP_TARGETS = {
    # CRT x87 class dispatch: jmp [edx + 0x10 + class] through the descriptors 0x81aa7a, 0x81aa9a, 0x81aaba, 0x81a4aa
    # (sinh, cosh, tanh, exp)
    0x7654f5: [0x769910, 0x76558c, 0x7655a2, 0x769984, 0x769962, 0x76559d, 0x769991, 0x769929, 0x7699b1, 0x765291,
               0x7653d1],
    # and through descriptor 0x819eb0 (fmod, two operands)
    0x765581: [0x75ede4, 0x765636, 0x7655cf, 0x765594, 0x7655cd, 0x7655f7],
}

# SIMD code behind feature tests the runtime fails (no MMX, SSE, SSE2 or 3DNow! in cpuid or IsProcessorFeaturePresent)
# or behind flags this executable never sets; these ranges trap if reached. The VP6 MMX routines run and are
# translated (codegen/mmx.py).
SIMD_GATED = [
    (0x68978d, 0x695137, 'D3DX PSGP: filled by 0x670fdf, 0x671152, 0x6713a1 from 0x641713 (IPFP 6/7, cpuid SSE2)'),
    (0x6d395f, 0x6d3f77, 'D3DX PSGP SSE/3DNow! helpers, called only by the PSGP routines'),
    (0x6d4460, 0x6d465e, 'D3DX PSGP 3DNow! helpers, called only by the PSGP routines'),
    (0x6de800, 0x6dec69, 'EA render SSE/3DNow! commands: 0x6da570 picks them by [0x81cb38]/[0x81cb54], never written'),
    (0x6e0990, 0x6e0f8d, 'EA render SSE/3DNow! paths behind [0x81cb38]/[0x81cb54], never written'),
    (0x6ffdb4, 0x700059, 'movie YUV MMX converters, formats 2-7: 0x5bf9b0 passes [0x800580] = 1, never written'),
    (0x715d38, 0x715e0e, 'VP6 SSE2 (0x708216; 0x71d02a: cpuid 1 edx bit 26)'),
    (0x717410, 0x719296, 'VP6 SSE2 (0x708216)'),
    (0x71a831, 0x71ae37, 'VP6 SSE2 (0x708216)'),
    (0x71e9e7, 0x71fb03, 'VP6 SSE2 (0x70d01a)'),
    (0x72c3e0, 0x72c47f, 'audio SSE: 0x728da4, [0x8b460f] bit 1 (0x729d16: cpuid 1 edx bit 25)'),
    (0x7302dd, 0x730c66, 'audio MPEG MMX: 0x730c66 behind [0x8b4a2c] (0x72d951: cpuid 1 edx bit 23)'),
    (0x733460, 0x7339d1, 'audio SSE: 0x72d369, [0x8b460f] bit 1'),
    (0x734aff, 0x734bf4, 'audio SSE: 0x734ce9, [0x8b4a20] bit 1 (0x72ccde: cpuid 1 edx bit 25)'),
    (0x75c9b0, 0x75ca04, 'CRT _CIpow: SSE2 path behind [0x8ba480] (0x7646d1: cpuid 1 edx bit 26)'),
    (0x75eb50, 0x75ee9b, 'CRT libm SSE2 paths behind [0x8ba480]'),
    (0x76469c, 0x765276, 'CRT SSE2 OS probe and pow kernel behind [0x8ba480]'),
    (0x76aa20, 0x76acdd, 'CRT libm SSE2 kernel behind [0x8ba480]'),
]

# Bank routines are translated by bankcode.py (library table 0x817FE0, loader 0x7212E5) and run by
# src/ug2/bankcode.cpp; routines it cannot translate are interpreted there.
BANK_LIBRARY_TABLE = 0x817FE0
BANK_DIR = 'SOUND'
# Library functions the translated routines call in place instead of returning to the runner at each call: the pure
# ones of src/ug2/audio_mixer.cpp (s_pure). Those in BANK_NATIVE_LIBRARY run natively (src/ug2/banklib.cpp).
BANK_DIRECT_LIBRARY = [
    0x71feef, 0x71fefb, 0x71ff03, 0x71ff0b, 0x7201fe, 0x72023c, 0x72025f, 0x7202fb, 0x720340, 0x720376,
    0x7203bd, 0x7203eb, 0x720434, 0x7204f3, 0x7205f3, 0x720684, 0x72069e, 0x7206cc, 0x7206f2, 0x720702,
    0x720728, 0x720738, 0x720767, 0x720784, 0x7207a0, 0x7207aa, 0x7207b4, 0x7207bf, 0x7207d3, 0x720e48,
    0x720f32, 0x720fd1, 0x720ff8, 0x72100b, 0x72101f,
]
BANK_NATIVE_LIBRARY = [
    0x71feef, 0x71fefb, 0x720340, 0x7203bd, 0x7203eb, 0x7204f3, 0x720684, 0x720738, 0x720767, 0x720784, 0x7207bf,
    0x720f32, 0x720fd1, 0x720ff8,
]
