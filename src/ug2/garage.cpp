// nfsu2.xyz's career garage on the Vita (Jah 2026-12-04), from nfsu2-web's runtime/garage.c (th0mk/nfsu2-web @9e02302,
// MIT): 10 car slots instead of 5, and Trade Car, a car of yours sold from the garage for 80 % of the money spent on
// it. Switched by scripts/NFSU2FreeRoam.ini GarageSlots (Vita Settings, Career), read at start-up: off, every hook
// below runs the game's own code alone.
//
// The game's garage (SPEED2.EXE v1.2, as garage.c has it): the player's cars are records in FEDatabase +0x3C0 (G_FECARS
// 0x83AD90): the career's 5 at +0x5954 (0x7F8 bytes each) and a table of all 91 records at +0x9BD8 that every list
// walks. A career car: +8 its handle (bStringHash "CAREER_SLOT_<n>"), +0x14 4, +0x434 its parts, +0x7F0 the money
// spent on it, +0x7F4 locked, +0x7F5 a car in it. A new career opens the first slot, each stage the next.
//
// Here the 5 stay where they are, so whatever reads them as the game does still finds 5 good ones, and 5 more (slots
// 6-10, CAREER_SLOT_5..9) are records of the same class in guest memory of our own. What looks a career car up or walks
// the list sees them after the game's own (the finds 0x503510, 0x503680, 0x5035C0, the walk 0x5162D0, the count
// 0x534850); the race's setups (0x525ED0, 0x526970, 0x53FEB0), which walk the table themselves, find the one driven in
// the table's last entry while they run; the shop's buys (0x547570), which look among the 5 alone, find a copy of the
// car driven in slot 1's record while they run (the browser hooks an instruction there; the Vita's translation has
// no instruction hooks). Slots open 2 a stage: each opening the game makes opens one more.
//
// Slots 6-10 are saved beside the profile, "NFS Underground 2/<NAME>/GARAGE.DAT", the browser's file: 'N2GA', 1, a
// fingerprint (FNV-1a) of the profile's car part, the cars driven, then the 5 records as the profile has its own 5.
// Written once the game has written its profile (a save file committed: win32::File::saveCommits) from the payload the
// game made for it (0x52A280). A GARAGE file of another car part (the profile changed elsewhere) is kept aside as
// GARAGE.OLD. The profile itself stays a stock one: the career's car, when it is one of slots 6-10, is saved as a car of
// the 5 (stand) and put back after the load (0x5344D0).
//
// Trade Car: on the garage's car select (UI_CareerCarSelect) with 2 cars or more, the help bar's button 0x40000
// (Button1: Square on the bottom bar) says "Trade Car" (the game's own text 0xE0F68E78) and asks the game's own unused
// question 0xB18C1000 ("You really want to trade this in? ... 80% of its cost."); Yes pays 80 % of +0x7F0 into the bank
// and empties the slot. Slot 1 must keep a car (the car lot's Back counts on it): the last car moves there.
//
// Not here, as the Vita has no use for them: player 2's cars (split screen), mod parts of added car types.
#include "garage.h"
#include <lib/file.h>
#include <platform/log.h>
#include <recomp.h>
#include <cstdio>
#include <cstring>
#include <strings.h>

extern "C"
{
const char* roam_opt(const char* name);                                       // roam_vita.cpp: the .ini's value
int roam_host_profile_file(const char* profile, const char* file, char* out, int n);
uint32_t garage_find(uint32_t db, uint32_t h);
}

namespace ug2
{

void sub_503510_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_503680_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_5035c0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_5162d0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_534850_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_525ed0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_526970_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_53feb0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_52a5d0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_516480_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_532830_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_551320_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_532cf0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_52a280_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_52a4c0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_516850_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_5344d0_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_547570_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_52d330_guest(win32::WinApplication* app, x86::CPU& cpu);
void sub_4dfc50_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace
{

using x86::reg32;
typedef void (*Guest)(win32::WinApplication*, x86::CPU&);

const reg32 FeDb          = 0x0083A9D0;   // FEDatabase
const reg32 FeDbKept      = 0x16778;      // ... the payload it compares with
const reg32 FeCars        = 0x0083AD90;   // player 1's cars (FEDatabase +0x3C0)
const reg32 CSlots        = 0x5954;       // the career's 5
const reg32 CTable        = 0x9BD8;       // the 91 records' table
const reg32 TableN        = 91;
const reg32 RecSz         = 0x7F8;
const reg32 RHandle       = 0x08;
const reg32 RUsed         = 0x10;
const reg32 RFlags        = 0x14;         // 4: a career car
const reg32 RParts        = 0x434;
const reg32 RSpent        = 0x7F0;
const reg32 RLocked       = 0x7F4;
const reg32 ROwned        = 0x7F5;
const unsigned XN         = 5;            // ours: slots 6 to 10
const unsigned Slots      = 10;
const reg32 SaveRec       = 2034;         // a career car in the profile
const reg32 CarsPart      = 39230;        // the payload's cars
const reg32 PName         = 53761;        // the payload: the profile's name, 32 bytes
const reg32 ProfileSize   = 54966;
const reg32 PayloadAt     = 36;
const reg32 PrCars        = 0x3B0;        // a profile (FEDatabase +0x10): its cars
const reg32 Career        = 0x0085AD40;
const reg32 KBank         = 0x7134;
const reg32 KStages       = 0x73C0;       // the first stage's reward mark
const reg32 KStageSz      = 0x104;
const unsigned KStagesN   = 8;
const reg32 KStage        = 0x7AF8;       // 0 the prologue, 1-5, 6 the career done
const reg32 KCar          = 0x8740;       // the car the career drives (0x863480)
const reg32 QrCar         = 0x0083AAB8;   // the Quick Race car
const reg32 GameMode      = 0x00850078;   // 1 career
const reg32 ProfileName   = 0x0083A9E0;   // player 1's profile: its name, +0x20 1 one is loaded
const reg32 OperatorNew   = 0x00575620;   // cdecl (size)
const reg32 RecNew        = 0x00525CF0;   // thiscall record: its constructor
const reg32 PartsClear    = 0x00503E70;   // thiscall record +0x434
const reg32 SlotHash      = 0x0050B990;   // cdecl (format, n) -> bStringHash of the text
const reg32 SlotFmt       = 0x00797E74;   // "CAREER_SLOT_%d"
const reg32 RecWrite      = 0x00516620;   // thiscall record (out, &left): a career car as the profile has it
const reg32 PartsRead     = 0x00504040;   // thiscall record +0x434 (in, &left)
const reg32 SetCar        = 0x00500BD0;   // thiscall Career (handle): the car it drives
const reg32 Dialog        = 0x00558750;   // cdecl (package, "", 0xF770, 0x61C, yes, no, no, 0, format, ...)
const reg32 EmptyString   = 0x00783FE5;
const reg32 ShowScript    = 0x00537C00;   // cdecl (package, group, script name, 1)
const reg32 SelectMake    = 0x004EE210;   // thiscall UI_CareerCarSelect: its list and the car shown, again
const reg32 HelpBar       = 0x008384D8;   // the PC help bar
const reg32 HelpBarSet    = 0x0054E6E0;   // thiscall help bar (buttons, package)
const char* const SelectPkg = "UI_CareerCarSelect.fng";
const reg32 ScPackage     = 0x04;
const reg32 ScButtons     = 0x20;
const reg32 ScItem        = 0x54;         // UI_CareerCarSelect: the car shown
const reg32 ScAt          = 0x5C;         // ... which of the list (1 the first)
const reg32 ItLocked      = 0x930;
const reg32 ItFree        = 0x931;
const reg32 ItHandle      = 0x920;
const reg32 HbTrade       = 0x40000;      // the help bar's PAD_BUTTON1 button
const reg32 TxtTradeCar   = 0xE0F68E78;   // "Trade Car"
const reg32 TxtTradeAsk   = 0xB18C1000;   // "You really want to trade this in? ... 80% of its cost."
const reg32 MsgButton1    = 0xC519BFC0;
const reg32 MsgNo         = 0x34DC1BCF;   // the screen's own UNDIM
const reg32 MsgTradeYes   = 0x6A7E1D05;   // ours: Yes to the question
const reg32 SGroup        = 0x47FF4E7C;
const reg32 SUndim        = 0x0079031C;   // "UNDIM"
const reg32 LangEntries   = 0x008383D8;   // the language table: {hash, text} pairs
const reg32 LangCount     = 0x008383D0;
const uint32_t Magic      = 0x4147324E;   // "N2GA"
const unsigned TradePct   = 80;
const char* const GarageFile = "GARAGE.DAT";
const char* const GarageOld  = "GARAGE.OLD";

// guest memory of ours: our 5 records, a new one (the template), scratch for the profile's form of them
reg32 s_blk = 0;
int s_on = -1;                                  // GarageSlots: -1 not read yet
reg32 xAt() { return s_blk; }
reg32 tmpl() { return s_blk + XN * RecSz; }
reg32 scratch() { return tmpl() + RecSz; }
reg32 scratchLeft() { return scratch() + XN * SaveRec; }
const reg32 BlkSz = XN * RecSz + RecSz + XN * SaveRec + 16;

bool on()
{
    if (s_on < 0)
    {
        const char* v = roam_opt("NFSU2_GARAGE_SLOTS");
        s_on = !v || (strcmp(v, "0") != 0 && strcasecmp(v, "off") != 0);
        pf::logInfo("garage: 10 slots and Trade Car %s", s_on ? "on" : "off (the game's 5)");
    }
    return s_on != 0;
}

reg32 callGuest(win32::WinApplication* app, x86::CPU& cpu, reg32 function, reg32 ecx, std::initializer_list<reg32> args)
{
    x86::CPU saved = cpu;
    reg32 esp = cpu.esp - 64;
    const reg32* a = args.begin();
    for (size_t i = args.size(); i-- > 0;)
        rc::st32(esp -= 4, a[i]);
    esp -= 4;
    cpu.esp = esp;
    cpu.ecx = ecx;
    app->dynamic_call(function, cpu);
    const reg32 result = cpu.eax;
    cpu = saved;
    return result;
}

void copy(reg32 to, reg32 from, reg32 n)
{
    memmove(rc::host(to), rc::host(from), n);
}

uint64_t fnv(const uint8_t* p, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    for (size_t i = 0; i < n; ++i)
    {
        h ^= p[i];
        h *= 0x100000001b3ull;
    }
    return h;
}

bool pkgIs(reg32 s, const char* name)
{
    char b[64];
    unsigned i = 0;
    if (!s || s >= 0x10000000u)
        return false;
    for (; i + 1 < sizeof b && rc::ld8(s + i); ++i)
        b[i] = char(rc::ld8(s + i));
    b[i] = 0;
    return strcasecmp(b, name) == 0;
}

void nameOf(reg32 payload, char* out)
{
    unsigned i = 0;
    for (; i < 32 && rc::ld8(payload + PName + i); ++i)
        out[i] = char(rc::ld8(payload + PName + i));
    out[i] = 0;
}

// ---- the slots -------------------------------------------------------------------------------------------------------

bool ours(reg32 db) { return db == FeCars; }
reg32 slot(unsigned i) { return i < 5 ? FeCars + CSlots + i * RecSz : xAt() + (i - 5) * RecSz; }
reg32 xfind(reg32 db, reg32 h)
{
    if (!ours(db) || !s_blk || !h)
        return 0;
    for (unsigned i = 0; i < XN; ++i)
    {
        const reg32 r = xAt() + i * RecSz;
        if (rc::ld32(r + RHandle) == h)
            return r;
    }
    return 0;
}
bool xis(reg32 r) { return s_blk && r >= xAt() && r < xAt() + XN * RecSz; }
unsigned count(reg32 field, int set)
{
    unsigned n = 0;
    for (unsigned i = 0; i < Slots; ++i)
        n += (rc::ld8(slot(i) + field) != 0) == (set != 0);
    return n;
}
unsigned openN() { return count(RLocked, 0); }
unsigned ownedN() { return count(ROwned, 1); }
int slotOf(reg32 r)
{
    for (unsigned i = 0; i < Slots; ++i)
        if (r && slot(i) == r)
            return int(i);
    return -1;
}
bool openNext()
{
    for (unsigned i = 0; i < Slots; ++i)
    {
        if (rc::ld8(slot(i) + RLocked))
        {
            rc::st8(slot(i) + RLocked, 0);
            return true;
        }
    }
    return false;
}
void openTo(unsigned n)
{
    while (openN() < (n > Slots ? Slots : n) && openNext())
        ;
}
// a record as a new one, as the game's 0x516480 makes a slot: no car, locked
void fresh(reg32 r, reg32 handle, int locked)
{
    copy(r, tmpl(), RecSz);
    rc::st32(r + RHandle, handle);
    rc::st32(r + RUsed, 1);
    rc::st32(r + RFlags, 4);
    rc::st8(r + RLocked, uint8_t(locked));
    rc::st8(r + ROwned, 0);
}
void xinit(win32::WinApplication* app, x86::CPU& cpu)
{
    for (unsigned i = 0; i < XN; ++i)
        fresh(xAt() + i * RecSz, callGuest(app, cpu, SlotHash, 0, { SlotFmt, 5 + i }), 1);
}
// our memory and records, the first time anything asks (and GarageSlots is on)
bool ensure(win32::WinApplication* app, x86::CPU& cpu)
{
    if (s_blk)
        return true;
    if (!on())
        return false;
    const reg32 b = callGuest(app, cpu, OperatorNew, 0, { BlkSz });
    if (!b)
    {
        pf::logError("garage: no guest memory for slots 6-10");
        s_on = 0;
        return false;
    }
    memset(rc::host(b), 0, BlkSz);
    s_blk = b;
    callGuest(app, cpu, RecNew, tmpl(), {});
    callGuest(app, cpu, PartsClear, tmpl() + RParts, {});
    xinit(app, cpu);
    pf::logInfo("garage: slots 6-10 at 0x%08x", unsigned(b));
    return true;
}

// our 5 as the profile has its own 5 (2,034 bytes each), into out
void xsave(win32::WinApplication* app, x86::CPU& cpu, uint8_t* out)
{
    rc::st32(scratchLeft(), XN * SaveRec);
    for (unsigned i = 0; i < XN; ++i)
        callGuest(app, cpu, RecWrite, xAt() + i * RecSz, { scratch() + i * SaveRec, scratchLeft() });
    memcpy(out, rc::host(scratch()), XN * SaveRec);
}
// ... and back, as 0x516850 reads the profile's: 20 bytes from +4, 0x418 from +0x18, +0x430, the two flags, the parts
void xload(win32::WinApplication* app, x86::CPU& cpu, const uint8_t* in)
{
    memcpy(rc::host(scratch()), in, XN * SaveRec);
    rc::st32(scratchLeft(), XN * SaveRec);
    for (unsigned i = 0; i < XN; ++i)
    {
        const reg32 r = xAt() + i * RecSz, s = scratch() + i * SaveRec;
        copy(r + 4, s, 20);
        copy(r + 0x18, s + 20, 0x418);
        rc::st32(r + 0x430, rc::ld32(s + 20 + 0x418));
        rc::st8(r + RLocked, rc::ld8(s + 1072));
        rc::st8(r + ROwned, rc::ld8(s + 1073));
        callGuest(app, cpu, PartsRead, r + RParts, { s + 1074, scratchLeft() });
    }
}

reg32 xnext(reg32 kinds, reg32 after)
{
    unsigned i = after ? (after - xAt()) / RecSz + 1 : 0;
    for (; i < XN; ++i)
    {
        const reg32 r = xAt() + i * RecSz;
        if (rc::ld32(r + RUsed) && (rc::ld32(r + RFlags) & kinds))
            return r;
    }
    return 0;
}

// a find (thiscall cars (handle) -> record): the table's, then ours
void find(win32::WinApplication* app, x86::CPU& cpu, Guest guest)
{
    const reg32 db = cpu.ecx, h = rc::ld32(cpu.esp + 4);
    guest(app, cpu);
    if (!cpu.eax)
        cpu.eax = xfind(db, h);
}

// The race's setups look the player's car up in the table themselves: one of ours goes in its last entry meanwhile.
reg32 s_swAt = 0, s_swWas = 0;
void swapIn()
{
    s_swAt = 0;
    if (!s_blk)
        return;
    const reg32 h = rc::ld32(GameMode) == 1 ? rc::ld32(Career + KCar) : rc::ld32(QrCar), x = xfind(FeCars, h);
    if (!x)
        return;
    s_swAt = FeCars + CTable + 4 * (TableN - 1);
    s_swWas = rc::ld32(s_swAt);
    rc::st32(s_swAt, x);
    pf::logInfo("garage: the race's car from slot %u", 6 + (x - xAt()) / RecSz);
}
void swapOut()
{
    if (s_swAt)
        rc::st32(s_swAt, s_swWas);
    s_swAt = 0;
}
void raceSetup(win32::WinApplication* app, x86::CPU& cpu, Guest guest)
{
    swapIn();
    guest(app, cpu);
    swapOut();
}

// Each stage's reward opens a slot (the game's), and one more: compared on the stages' reward marks.
int s_inStage = 0;
unsigned s_loads = 0;
void stages(win32::WinApplication* app, x86::CPU& cpu, Guest guest)
{
    if (s_inStage || !s_blk)
    {
        guest(app, cpu);
        return;
    }
    reg32 was[KStagesN];
    const unsigned open0 = openN(), loads = s_loads;
    for (unsigned k = 0; k < KStagesN; ++k)
        was[k] = rc::ld32(Career + KStages + k * KStageSz);
    s_inStage = 1;
    guest(app, cpu);
    s_inStage = 0;
    unsigned n = 0;
    for (unsigned k = 0; k < KStagesN; ++k)
        n += !was[k] && rc::ld32(Career + KStages + k * KStageSz);
    if (!n || loads != s_loads)
        return;
    openTo(open0 + 2 * n);
    pf::logInfo("garage: a new stage, %u of %u slots open", openN(), Slots);
}

// ---- the profile -----------------------------------------------------------------------------------------------------

// What a profile's payload leaves to us: slots 6-10, and the cars driven when they are among them, with the car of the
// 5 the payload names instead.
struct State
{
    reg32 drive, qr, stand;
    uint8_t cars[XN * SaveRec];
};
struct Built
{
    char name[33];
    uint64_t fp;
    State st;
    unsigned seq;
};
Built s_built[4];
unsigned s_seq = 0;
struct
{
    bool on;
    char name[33];
    uint64_t fp;
    State st;
} s_kept;
State s_now, s_read;
struct
{
    bool on;
    reg32 drive, qr, stand;
} s_back;
bool s_topup = false;
char s_topupName[33];

reg32 xowned(reg32 h)
{
    const reg32 r = xfind(FeCars, h);
    return r && rc::ld8(r + ROwned) ? r : 0;
}
reg32 firstCar(unsigned n)
{
    for (unsigned i = 0; i < n; ++i)
        if (rc::ld8(slot(i) + ROwned))
            return rc::ld32(slot(i) + RHandle);
    return 0;
}
void stateOf(win32::WinApplication* app, x86::CPU& cpu, State* st)
{
    xsave(app, cpu, st->cars);
    st->drive = st->qr = st->stand = 0;
    const reg32 stand = firstCar(5);
    if (!stand)
        return;
    if (xowned(rc::ld32(Career + KCar)))
        st->drive = rc::ld32(Career + KCar);
    if (xowned(rc::ld32(QrCar)))
        st->qr = rc::ld32(QrCar);
    if (st->drive || st->qr)
        st->stand = stand;
}
bool differ(const State& a, const State& b)
{
    return a.drive != b.drive || a.qr != b.qr || memcmp(a.cars, b.cars, sizeof a.cars) != 0;
}

bool readGarage(const char* name, uint64_t fp, State* st)
{
    char path[512];
    if (!roam_host_profile_file(name, GarageFile, path, int(sizeof path)))
        return false;
    FILE* in = fopen(path, "rb");
    if (!in)
        return false;
    uint32_t hd[8] = {};
    const bool ok = fread(hd, sizeof hd, 1, in) == 1 && fread(st->cars, sizeof st->cars, 1, in) == 1;
    fclose(in);
    if (!ok || hd[0] != Magic || hd[1] != 1)
    {
        pf::logInfo("garage: %s: its GARAGE file is not one of ours", name);
        return false;
    }
    if (hd[2] != uint32_t(fp) || hd[3] != uint32_t(fp >> 32))
    {
        char old[512];
        const bool kept = roam_host_profile_file(name, GarageOld, old, int(sizeof old)) && rename(path, old) == 0;
        pf::logInfo("garage: %s: its GARAGE file is of another save of it (the profile changed elsewhere): not used, %s",
                    name, kept ? "kept as GARAGE.OLD" : "COULD NOT KEEP IT ASIDE");
        return false;
    }
    st->drive = hd[4];
    st->qr = hd[5];
    st->stand = hd[6];
    return true;
}
void loadState(win32::WinApplication* app, x86::CPU& cpu, const State& st)
{
    xload(app, cpu, st.cars);
    if (st.drive || st.qr)
    {
        s_back.on = true;
        s_back.drive = st.drive;
        s_back.qr = st.qr;
        s_back.stand = st.stand;
    }
}
// a car handle at `at` that names an empty slot 6-10: the first car you have
void notEmpty(reg32 at, const char* what)
{
    const reg32 h = rc::ld32(at), r = xfind(FeCars, h);
    reg32 to;
    if (!r || rc::ld8(r + ROwned) || !(to = firstCar(Slots)))
        return;
    rc::st32(at, to);
    pf::logInfo("garage: %s was in the empty slot %d: now the first car you have", what, slotOf(r) + 1);
}

// The GARAGE file beside the profile the game wrote, from the payload made for it.
bool profileWritten(bool quiet)
{
    if (!s_blk || !rc::ld8(ProfileName + 0x20))
        return false;
    char name[33];
    unsigned n = 0;
    for (; n < 32 && rc::ld8(ProfileName + n); ++n)
        name[n] = char(rc::ld8(ProfileName + n));
    name[n] = 0;
    char path[512];
    if (!name[0] || !roam_host_profile_file(name, name, path, int(sizeof path)))
        return false;
    static uint8_t f[ProfileSize];
    FILE* in = fopen(path, "rb");
    if (!in)
        return false;
    const size_t got = fread(f, 1, sizeof f, in);
    fclose(in);
    if (got != ProfileSize || memcmp(f, "20CM", 4) != 0)
        return false;
    const uint64_t fp = fnv(f + PayloadAt, CarsPart);
    int best = -1;
    for (int k = 0; k < 4; ++k)
        if (s_built[k].seq && s_built[k].fp == fp && !strcasecmp(s_built[k].name, name)
            && (best < 0 || s_built[k].seq > s_built[best].seq))
            best = k;
    if (best < 0)
    {
        if (!quiet)
            pf::logInfo("garage: %s written: no payload of ours matches it (yet)", name);
        return false;
    }
    static unsigned s_written = 0;
    if (s_built[best].seq == s_written)
        return true;
    s_written = s_built[best].seq;
    const State& st = s_built[best].st;
    char g[512];
    if (!roam_host_profile_file(name, GarageFile, g, int(sizeof g)))
        return false;
    FILE* o = fopen(g, "wb");
    if (!o)
    {
        pf::logError("garage: %s: cannot write its GARAGE file", name);
        return true;
    }
    const uint32_t hd[8] = { Magic, 1, uint32_t(fp), uint32_t(fp >> 32), st.drive, st.qr, st.stand, 0 };
    bool ok = fwrite(hd, sizeof hd, 1, o) == 1 && fwrite(st.cars, sizeof st.cars, 1, o) == 1;
    ok = fclose(o) == 0 && ok;
    unsigned cars = 0;
    for (unsigned k = 0; k < XN; ++k)
        cars += st.cars[k * SaveRec + 1073] != 0;
    pf::logInfo("garage: %s: slots 6-10 saved (%u cars)%s%s", name, cars, st.drive ? ", the career's car one of them" : "",
                ok ? "" : ": WRITE FAILED");
    return true;
}

// ---- Trade Car -------------------------------------------------------------------------------------------------------

unsigned s_poll = 0;            // frames left to look for the profile file holding the newest payload
bool s_selectBar = false;       // the help bar's last fill was the garage's car select's, with Trade Car
reg32 s_trade = 0;              // the handle Trade Car asks about

reg32 languageText(reg32 hash)
{
    const reg32 table = rc::ld32(LangEntries), n = rc::ld32(LangCount);
    for (reg32 i = 0; table && i < n; ++i)
        if (rc::ld32(table + 8 * i) == hash)
            return rc::ld32(table + 8 * i + 4);
    return 0;
}

bool tradeAsk(win32::WinApplication* app, x86::CPU& cpu, reg32 scr)
{
    const reg32 it = rc::ld32(scr + ScItem);
    if (!s_blk || rc::ld32(GameMode) != 1 || !it || rc::ld8(it + ItLocked) || rc::ld8(it + ItFree) || ownedN() < 2)
        return false;
    const reg32 h = rc::ld32(it + ItHandle), r = garage_find(FeCars, h);
    if (!r || slotOf(r) < 0 || !rc::ld8(r + ROwned))
        return false;
    s_trade = h;
    // the dialog's text is a printf format, and the question's "80% of its cost" is none: "%s" with it, its % doubled
    // (the text it made is printed as a format once more on the screen)
    const reg32 q = languageText(TxtTradeAsk), fmt = scratch(), t = scratch() + 4;
    if (!q)
        return false;
    rc::st8(fmt, '%');
    rc::st8(fmt + 1, 's');
    rc::st8(fmt + 2, 0);
    reg32 n = 0;
    for (reg32 i = 0; rc::ld8(q + i) && n + 3 < 0x400; ++i)
    {
        if (rc::ld8(q + i) == '%')
            rc::st8(t + n++, '%');
        rc::st8(t + n++, rc::ld8(q + i));
    }
    rc::st8(t + n, 0);
    callGuest(app, cpu, Dialog, 0, { rc::ld32(scr + ScPackage), EmptyString, 0xF770, 0x61C, MsgTradeYes, MsgNo, MsgNo, 0, fmt, t });
    pf::logInfo("garage: Trade Car asked for the car in slot %d", slotOf(r) + 1);
    return true;
}

void handlesMove(reg32 from, reg32 to)
{
    if (rc::ld32(Career + KCar) == from)
        rc::st32(Career + KCar, to);
    if (rc::ld32(QrCar) == from)
        rc::st32(QrCar, to);
}

void trade(win32::WinApplication* app, x86::CPU& cpu, reg32 scr)
{
    const reg32 r = garage_find(FeCars, s_trade), pkg = rc::ld32(scr + ScPackage);
    const int s = r ? slotOf(r) : -1;
    callGuest(app, cpu, ShowScript, 0, { pkg, SGroup, SUndim, 1 });
    if (s < 0 || !rc::ld8(r + ROwned) || ownedN() < 2)
        return;
    const reg32 spent = rc::ld32(r + RSpent), pay = reg32(uint64_t(spent) * TradePct / 100);
    rc::st32(Career + KBank, rc::ld32(Career + KBank) + pay);
    fresh(r, s_trade, 0);
    // the game counts on slot 1 having a car (the car lot's Back): the last car moves there
    if (s == 0)
    {
        for (int k = int(Slots) - 1; k > 0; --k)
        {
            const reg32 q = slot(unsigned(k));
            if (!rc::ld8(q + ROwned))
                continue;
            const reg32 hq = rc::ld32(q + RHandle);
            for (reg32 o = 4; o < RecSz; o += 4)
                if (o != RHandle)
                    rc::st32(r + o, rc::ld32(q + o));
            fresh(q, hq, 0);
            handlesMove(hq, s_trade);
            pf::logInfo("garage: the car in slot %d moved to slot 1", k + 1);
            break;
        }
    }
    // the one you drive, and the Quick Race car: not the empty slot, the first car you have
    const reg32 kr = garage_find(FeCars, rc::ld32(Career + KCar)), qr = garage_find(FeCars, rc::ld32(QrCar));
    if (kr && slotOf(kr) >= 0 && !rc::ld8(kr + ROwned))
        callGuest(app, cpu, SetCar, Career, { firstCar(Slots) });
    if (qr && slotOf(qr) >= 0 && !rc::ld8(qr + ROwned))
        rc::st32(QrCar, firstCar(Slots));
    pf::logInfo("garage: traded the car in slot %d for $%u (%u%% of $%u spent on it), %u cars left, the bank $%u", s + 1,
                unsigned(pay), TradePct, unsigned(spent), ownedN(), unsigned(rc::ld32(Career + KBank)));
    rc::st32(scr + ScAt, 1);        // the list starts again at its first
    callGuest(app, cpu, SelectMake, scr, {});
    callGuest(app, cpu, HelpBarSet, rc::ld32(HelpBar), { rc::ld32(scr + ScButtons), pkg });
}

}

namespace garage
{

void beforeHelpBar(x86::CPU& cpu)
{
    s_selectBar = false;
    if (!s_blk || rc::ld32(GameMode) != 1 || !pkgIs(rc::ld32(cpu.esp + 8), SelectPkg))
        return;
    const unsigned cars = ownedN();
    if (cars >= 2)
    {
        rc::st32(cpu.esp + 4, rc::ld32(cpu.esp + 4) | HbTrade);
        s_selectBar = true;
    }
    pf::logInfo("garage: the garage, %u cars, %u of %u slots open%s", cars, openN(), Slots, cars >= 2 ? ", Trade Car" : "");
}

void frame()
{
    // A save the game wrote: test35's pause and career saves never moved File::saveCommits (no GARAGE file was
    // written, Jah 2026-12-04), so the profile file itself is also looked at every second for a while after each
    // payload the game makes, until it holds that payload.
    static unsigned s_saves = win32::File::saveCommits();
    const unsigned now = win32::File::saveCommits();
    if (now != s_saves)
    {
        s_saves = now;
        if (profileWritten(false))
            s_poll = 0;
        return;
    }
    if (s_poll && --s_poll % 60 == 0 && profileWritten(s_poll != 0))
        s_poll = 0;
}

}

namespace native
{

void sub_503510(win32::WinApplication* app, x86::CPU& cpu) { find(app, cpu, sub_503510_guest); }
void sub_503680(win32::WinApplication* app, x86::CPU& cpu) { find(app, cpu, sub_503680_guest); }
void sub_5035c0(win32::WinApplication* app, x86::CPU& cpu) { find(app, cpu, sub_5035c0_guest); }

// thiscall cars (kinds, after) -> the next record in use of those kinds, 0: no more; ret 8
void sub_5162d0(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 db = cpu.ecx, kinds = rc::ld32(cpu.esp + 4), after = rc::ld32(cpu.esp + 8);
    if (!ours(db) || !s_blk)
    {
        sub_5162d0_guest(app, cpu);
        return;
    }
    if (xis(after))
    {
        cpu.eax = xnext(kinds, after);
        cpu.esp += 4 + 8;
        return;
    }
    sub_5162d0_guest(app, cpu);
    if (!cpu.eax)
        cpu.eax = xnext(kinds, 0);
}

// thiscall cars (kinds, what) -> how many in use of those kinds; a career car counts with a car in it
void sub_534850(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 db = cpu.ecx, kinds = rc::ld32(cpu.esp + 4);
    sub_534850_guest(app, cpu);
    if (!ours(db) || !s_blk || !(kinds & 4) || cpu.terminate)
        return;
    reg32 n = cpu.eax;
    for (unsigned i = 0; i < XN; ++i)
    {
        const reg32 r = xAt() + i * RecSz;
        if (!rc::ld32(r + RUsed) || !(rc::ld32(r + RFlags) & kinds) || !rc::ld8(r + ROwned))
            continue;
        if (callGuest(app, cpu, rc::ld32(rc::ld32(r) + 4), r, {}) != 0xFFFFFFFFu)     // its car type: one of the game's
            ++n;
    }
    cpu.eax = n;
}

void sub_525ed0(win32::WinApplication* app, x86::CPU& cpu) { raceSetup(app, cpu, sub_525ed0_guest); }
void sub_526970(win32::WinApplication* app, x86::CPU& cpu) { raceSetup(app, cpu, sub_526970_guest); }
void sub_53feb0(win32::WinApplication* app, x86::CPU& cpu) { raceSetup(app, cpu, sub_53feb0_guest); }

// thiscall cars: the 5 slots as a new profile's; ours too
void sub_52a5d0(win32::WinApplication* app, x86::CPU& cpu)
{
    sub_52a5d0_guest(app, cpu);
    if (!cpu.terminate)
        ensure(app, cpu);
}
void sub_516480(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 db = cpu.ecx;
    sub_516480_guest(app, cpu);
    if (!cpu.terminate && ours(db) && ensure(app, cpu))
        xinit(app, cpu);
}
// thiscall Career (1): a new career, its first slot open; and the second
void sub_532830(win32::WinApplication* app, x86::CPU& cpu)
{
    sub_532830_guest(app, cpu);
    if (s_blk)
        openTo(2);
}
void sub_551320(win32::WinApplication* app, x86::CPU& cpu) { stages(app, cpu, sub_551320_guest); }
void sub_532cf0(win32::WinApplication* app, x86::CPU& cpu) { stages(app, cpu, sub_532cf0_guest); }

// thiscall profile (out, size): the payload, naming the stand-in for a car of ours driven; what our slots are in it
void sub_52a280(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 db = cpu.ecx + PrCars, out = rc::ld32(cpu.esp + 4), size = rc::ld32(cpu.esp + 8);
    if (!s_blk || !ours(db) || size < PName + 32)
    {
        sub_52a280_guest(app, cpu);
        return;
    }
    static State st;
    stateOf(app, cpu, &st);
    const reg32 k = rc::ld32(Career + KCar), q = rc::ld32(QrCar);
    if (st.drive)
        rc::st32(Career + KCar, st.stand);
    if (st.qr)
        rc::st32(QrCar, st.stand);
    sub_52a280_guest(app, cpu);
    rc::st32(Career + KCar, k);
    rc::st32(QrCar, q);
    // kept by name and car part: the newest of each
    char name[33];
    nameOf(out, name);
    const uint64_t fp = fnv(rc::host(out), CarsPart);
    unsigned at = 0;
    for (unsigned i = 1; i < 4; ++i)
        if (s_built[i].seq < s_built[at].seq)
            at = i;
    for (unsigned i = 0; i < 4; ++i)
        if (s_built[i].seq && s_built[i].fp == fp && !strcmp(s_built[i].name, name))
        {
            at = i;
            break;
        }
    memcpy(s_built[at].name, name, sizeof name);
    s_built[at].fp = fp;
    s_built[at].st = st;
    s_built[at].seq = ++s_seq;
    s_poll = 60 * 60;
    if (out == rc::ld32(FeDb + FeDbKept))
    {
        s_kept.st = st;
        s_kept.fp = fp;
        s_kept.on = true;
        memcpy(s_kept.name, name, sizeof name);
    }
}

// thiscall FEDatabase -> al: anything to save (its payload now against the one it kept); slots 6-10 too
void sub_52a4c0(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 kept = rc::ld32(cpu.ecx + FeDbKept);
    sub_52a4c0_guest(app, cpu);
    if ((cpu.eax & 0xFF) || !kept || !s_kept.on || !s_blk || cpu.terminate)
        return;
    stateOf(app, cpu, &s_now);
    if (differ(s_now, s_kept.st))
    {
        cpu.eax = (cpu.eax & ~0xFFu) | 1u;
        pf::logInfo("garage: slots 6-10 changed: something to save");
    }
}

// thiscall cars (in, size): a profile's cars into these; ours from its GARAGE file, or, the game going back to the
// payload it kept (0x5347C0), as they were when it was made. (0x534770's cars-only load jumps here too.)
void sub_516850(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 db = cpu.ecx, in = rc::ld32(cpu.esp + 4), size = rc::ld32(cpu.esp + 8);
    sub_516850_guest(app, cpu);
    ++s_loads;
    if (cpu.terminate || !ours(db) || !ensure(app, cpu))
        return;
    s_back.on = false;
    const x86::CPU saved = cpu;
    xinit(app, cpu);
    char name[33] = "";
    const uint64_t fp = size >= CarsPart ? fnv(rc::host(in), CarsPart) : 0;
    if (size >= PName + 32)
        nameOf(in, name);
    if (s_kept.on && in == rc::ld32(FeDb + FeDbKept) && fp == s_kept.fp && (!name[0] || !strcmp(name, s_kept.name)))
    {
        loadState(app, cpu, s_kept.st);
        pf::logInfo("garage: back to the kept payload: slots 6-10 as then, %u cars of yours, %u of %u slots open", ownedN(),
                    openN(), Slots);
    }
    else if (name[0])
    {
        if (readGarage(name, fp, &s_read))
        {
            loadState(app, cpu, s_read);
            pf::logInfo("garage: %s: slots 6-10 from its GARAGE file, %u cars of yours, %u of %u slots open", name, ownedN(),
                        openN(), Slots);
        }
        else
        {
            // 2 a stage, once the career (its stage) has loaded too: 0x5344D0's end
            s_topup = true;
            memcpy(s_topupName, name, sizeof s_topupName);
        }
    }
    else
    {
        // the cars alone: the game's own rule had a slot a stage
        openTo(2 * openN());
        pf::logInfo("garage: (cars only) no slots 6-10 saved, %u of %u slots open", openN(), Slots);
    }
    cpu = saved;
}

// thiscall profile (in, size, 1): a profile loaded (its cars, the career, the options); the cars driven as they were
void sub_5344d0(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 db = cpu.ecx + PrCars;
    s_topup = false;
    sub_5344d0_guest(app, cpu);
    if (cpu.terminate || !s_blk || !ours(db))
        return;
    const x86::CPU saved = cpu;
    if (s_topup)
    {
        const reg32 stage = rc::ld32(Career + KStage);
        openTo(stage <= 1 ? 2 : 2 * stage);
        pf::logInfo("garage: %s: no slots 6-10 saved, stage %u: %u of %u slots open", s_topupName, unsigned(stage), openN(),
                    Slots);
        s_topup = false;
    }
    if (s_back.on)
    {
        reg32 r;
        if (s_back.drive && rc::ld32(Career + KCar) == s_back.stand && (r = xowned(s_back.drive)))
        {
            rc::st32(Career + KCar, s_back.drive);
            pf::logInfo("garage: the career drives the car in slot %d", slotOf(r) + 1);
        }
        if (s_back.qr && rc::ld32(QrCar) == s_back.stand && xowned(s_back.qr))
            rc::st32(QrCar, s_back.qr);
        s_back.on = false;
    }
    notEmpty(Career + KCar, "the career's car");
    notEmpty(QrCar, "the Quick Race car");
    // a career past the prologue whose car is in none of the 10 slots, while it has cars: the first car you have
    const reg32 h = rc::ld32(Career + KCar);
    reg32 to;
    if (rc::ld32(Career + KStage) >= 1 && slotOf(garage_find(FeCars, h)) < 0 && (to = firstCar(Slots)))
    {
        callGuest(app, cpu, SetCar, Career, { to });
        pf::logInfo("garage: the career's car 0x%08x was in none of the slots: now the first car you have", unsigned(h));
    }
    cpu = saved;
}

// The shop's buys (thiscall screen) add each part to the career car they find among the 5 by handle (its +0x434 and
// the money spent, +0x7F0), and then write the shop's car into the record the shop holds ([screen +0x2C] +0x18,
// 0x503950: ours itself). A car of ours driven: slot 1's record holds a copy of it while they run, so they find it
// there; then the copy's +0x434..+0x7F4 go to ours and slot 1's record is as it was. (test35 swapped the two records
// for the call: the shop's car went into slot 1's car's data, which went back to slot 1: Jah's paint and vinyls
// lost on leaving the shop.)
void sub_547570(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 x = s_blk && rc::ld32(GameMode) == 1 ? xowned(rc::ld32(Career + KCar)) : 0;
    if (!x)
    {
        sub_547570_guest(app, cpu);
        return;
    }
    static uint8_t keep[RecSz];
    const reg32 s1 = slot(0);
    memcpy(keep, rc::host(s1), RecSz);
    copy(s1, x, RecSz);
    sub_547570_guest(app, cpu);
    copy(x + RParts, s1 + RParts, RLocked - RParts);
    memcpy(rc::host(s1), keep, RecSz);
    pf::logInfo("garage: the shop's buy for the car in slot %u", 6 + (x - xAt()) / RecSz);
}

// the help bar's text of a button (bit): Trade Car on the garage's car select
void sub_52d330(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 b = rc::ld32(cpu.esp + 4);
    sub_52d330_guest(app, cpu);
    if (b == HbTrade && s_selectBar)
        cpu.eax = TxtTradeCar;
}

// UI_CareerCarSelect's messages (thiscall msg, a, b, c; ret 0x10): Square (Button1) asks, Yes trades
void sub_4dfc50(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 m = rc::ld32(cpu.esp + 4), scr = cpu.ecx;
    if (s_blk && (m == MsgTradeYes || (m == MsgButton1 && tradeAsk(app, cpu, scr))))
    {
        if (m == MsgTradeYes)
            trade(app, cpu, scr);
        cpu.esp += 4 + 0x10;
        return;
    }
    sub_4dfc50_guest(app, cpu);
}

}

}

// the runtime's own lookups (mprace.c, drift.c, stance_vita.c): the table's, then ours
extern "C" uint32_t garage_find(uint32_t db, uint32_t h)
{
    using namespace ug2;
    if (!h || db + CTable + 4 * TableN >= 0x10000000u)
        return 0;
    for (reg32 i = 0; i < TableN; ++i)
    {
        const reg32 r = rc::ld32(db + CTable + 4 * i);
        if (r && rc::ld32(r + RHandle) == h)
            return r;
    }
    return xfind(db, h);
}
