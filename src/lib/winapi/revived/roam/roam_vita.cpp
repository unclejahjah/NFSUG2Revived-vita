// Free roam with other players on the Vita: nfsu2-web's free-roam mod (runtime/roam_game.c, roam_core.c), built as
// for the PC's NFSU2FreeRoam.asi (-DROAM_HOST_WIN: the same features as the PC plugin), and installed the way the PC
// plugin is: its settings file scripts/NFSU2FreeRoam.ini in the game folder, with the PC's [FreeRoam] keys, and its
// log beside it (scripts/NFSU2FreeRoam.log). No .ini, or Enable = 0: free roam stays off, as without the plugin.
//
// The game side runs where the PC plugin runs it, from GameLoop's debug hook (src/ug2/freeroam.cpp), on the game's
// main thread. The network is the browser game's (runtime/web/roam_web.c): the free-roam mailbox, which the Revived
// link (revived_link.cpp) carries to the server's switch and its free-roam hub, so the Vita meets the players of
// nfsu2.xyz. That needs network=revived.
#include <freeroam.h>
#include <game_folder.h>
#include <careerxyz.h>
#include <garage.h>
#include <tripcover.h>
#include <controlspack.h>
#include <winapi/revived.h>
#include <lib/memmap.h>
#include <lib/guestmodule.h>
#include <lib/heap.h>
#include <lib/file.h>
#include <lib/controls.h>
extern "C"
{
#include "horn.h"     // (C headers of nfsu2-web's, without their own extern "C")
#include "carsfx.h"
#include "phrases.h"  // (quick chat's library: the phrases' categories, the groups' names)
}
#include <lib/gamepad.h>
#include <platform/time.h>
#include <platform/ime.h>
#include <platform/config.h>
#include <lib/winapp.h>
#include <platform/log.h>
#include <platform/cloud_saves.h>
#include <recomp.h>

#include <psp2/kernel/processmgr.h>
#include <psp2/power.h>
#include <psp2/kernel/threadmgr.h>

#include <pthread.h>

#include <algorithm>
#include <cstdarg>
#include <cmath>
#include <platform/sync.h>
#include <cstdio>
#include <sys/stat.h>
#include <cstdlib>
#include "mp/cpu_regs.h"   // (the C files' CPU: gpsdistance_hud's registers)
#include <cstring>
#include <strings.h>
#include <string>
#include <vector>

extern "C"
{
extern uint8_t* nfsu2_guest_base;
void roam_game_frame(struct CPU* c);
void roam_game_hud(struct CPU* c);
const char* roam_game_phrase(int i);
// multiplayer races from free roam (roam_game.c mp_*, mp/mprace.c): the trip through the game's LAN race, a step a
// frame, menus included; its input is the trip's while it drives the menus
struct CPU;
void mprace_frame(struct CPU* c);
int mprace_owns_input(void);
void mprace_player_cancel(void);
void mp_vita_port_frame(void);
void showoff_frame(struct CPU* c);   // showoff.c: the hood, the trunk and the doors (Select + L)
void drift_frame(struct CPU* c);     // drift.c: drift mode (drift_button) and drift battles
void roam_vita_tap(unsigned dik);
int roam_vita_can_host(void);
const char* roam_vita_no_host_why(void);
void roam_vita_cover(const char* lines);
void roam_vita_host_room_release(void);
int roam_host_hud_line(char* tx, int n);
int roam_host_chat_menu(const char** title, const char** keys, const char** texts, int max, char* hint, int hintSize);
void roam_host_net_thread(void);
void hiddenraces_frame(void);        // hiddenraces.c: Show hidden races (HiddenRaces)
void travel_frame(void);            // travel_vita.c: the phone's Tracks (the race tracks' maps)
void plates_frame(void);             // plates_vita.c: the plates' textures the cars want (its guest calls on this CPU)
void gpsdistance_hud(struct CPU* c); // gpsdistance.c: GPS distance (GpsDistance)
uint64_t roam_host_run_us(void);
void revived_link_control_send(const char* json);   // revived_link.cpp
uint32_t roam_win_call(uint32_t fn, uint32_t ecx, uint32_t edx, int n, const uint32_t* args);
}
bool revived_link_ensure();

namespace
{

// The game folder the port chose (game_folder.h: ux0:data/NFSU2REVD, or an older folder not yet moved).
const std::string GameFolderPath = ug2::gameFolder();
const std::string IniPathText = GameFolderPath + "/scripts/NFSU2FreeRoam.ini";
const std::string LogPathText = GameFolderPath + "/scripts/NFSU2FreeRoam.log";
const char* const GameFolder = GameFolderPath.c_str();
const char* const IniPath = IniPathText.c_str();
const char* const LogPath = LogPathText.c_str();

// The PC plugin's settings (win/roam_asi/roam_asi.c OPTS): the environment name roam_game.c asks for, the .ini key.
const struct { const char *name, *key, *def; } Opts[] = {
    { "NFSU2_ROAM",             "Enable",      "1" },   // installing the .ini is the opt-in, as the .asi on PC
    { "NFSU2_ROAM_NAME",        "Name",        ""  },
    { "NFSU2_ROAM_PORT",        "Port",        ""  },
    { "NFSU2_ROAM_PEERS",       "Peers",       ""  },
    { "NFSU2_ROAM_COLLIDE",     "Collide",     ""  },
    { "NFSU2_ROAM_DISCOVERY",   "Discovery",   ""  },
    { "NFSU2_ROAM_ROOM",        "Room",        ""  },
    { "NFSU2_ROAM_CREW",        "Crew",        ""  },
    { "NFSU2_ROAM_CREW_RGB",    "CrewColours", ""  },
    // fewer than the PC's 33 and 5: with 49 players near, free roam's own work took 11.6 ms a frame on the Vita
    // (25 us alone) and the game ran at half speed; every car shown is a car load, 2 to 5 s each (2026-11-21)
    { "NFSU2_ROAM_MAX_PLAYERS", "MaxPlayers",  "8" },
    { "NFSU2_ROAM_MAX_CARS",    "MaxCars",     "2" },
    { "NFSU2_ROAM_RATE",        "Rate",        ""  },
    { "NFSU2_ROAM_DELAY",       "Delay",       ""  },
    { "NFSU2_ROAM_EXTRAP",      "Extrap",      ""  },
    { "NFSU2_ROAM_CARPOOL_KB",  "CarPoolKB",   ""  },
    { "NFSU2_ROAM_NETTHREAD",   "NetThread",   ""  },
    { "NFSU2_ROAM_LOG",         "Log",         "1" },
    // the browser game's own (settings.ini roam_labels, roam_flag), which the PC plugin has not: names over the other
    // players' cars, and our flag before our name (a code of flags.dat: gb, us, gb-eng)
    { "NFSU2_ROAM_LABELS",      "Names",       "1" },
    { "NFSU2_ROAM_FLAG",        "Flag",        ""  },
    // the flags before the names drawn on this screen (1) or not (0): ours and everyone else's
    { "NFSU2_ROAM_SHOW_FLAGS",  "ShowFlags",   "1" },
    // multiplayer races from free roam (roam_game.c mp_*): lobbies at the race markers, joined with the race's button
    // (outruns between players, roam_game.c du_*, are always on as on nfsu2.xyz: NFSU2_ROAM_DUELS unset is on)
    { "NFSU2_ROAM_MPRACES",     "Races",       "1" },
    // the game's own ring on the ground at each race spot with no marker of the game's (won, or not open in the
    // career): always the race type's own ring, lobby or not
    { "NFSU2_ROAM_RACE_RINGS",  "RaceRings",   "1" },
    { "NFSU2_ROAM_SAY",         "QuickChat",   "1" },
    // quick chat's sixteen phrases in four groups of four (nfsu2.xyz's settings.ini quick_chat_phrases and
    // quick_chat_groups): the phrases' numbers (phrases.h) joined by commas, group by group, up, right, down, left;
    // the groups' names (the library's categories: hi, reply, thanks, nice, drive, meet, race, react, help, quote)
    { "NFSU2_ROAM_SAYS",        "QuickChatPhrases", "" },
    { "NFSU2_ROAM_SAY_GROUPS",  "QuickChatGroups",  "" },
    // horns between players: yours (dual, single, truck, train, klaxon, cucaracha, clown, trombone, sputter; off: none,
    // the others' still heard), and the other players' engines, nitrous and hydraulics heard from their cars
    { "NFSU2_ROAM_HORN",        "Horn",        "dual" },
    { "NFSU2_ROAM_CARSFX",      "CarSounds",   "1" },
    // (the show-off, the player messages, the garage's 10 slots and the drift angle meter are always on, as on
    // nfsu2.xyz: Jah 2026-12-04 took their Vita Settings rows out)
    // nfsu2.xyz's mods, free roam with others on or off: the career's hidden races on the map (hiddenraces.c), the
    // distance to the GPS destination under its arrow (gpsdistance.c)
    { "NFSU2_SHOW_HIDDEN_RACES", "HiddenRaces", "0" },
    { "NFSU2_GPS_DISTANCE",     "GpsDistance", "0" },
    // nfsu2.xyz's Race again (careerxyz.cpp): won races of the career's finished stages back on the map, a few at a
    // time (RaceAgainCount, 1 to 8), their prize paid again
    { "NFSU2_RACE_AGAIN",       "RaceAgain",   "0" },
    { "NFSU2_RACE_AGAIN_COUNT", "RaceAgainCount", "3" },
    // our license plate, up to 8 capitals and digits, sent to the other players in free roam (nfsu2.xyz's
    // license_plate, roam_core.c's HELLO, core 17): "" the game's own
    { "NFSU2_LICENSE_PLATE",    "Plate",       ""  },
    // the Corolla's factory stickers (corolla_vita.c): 0 takes the GT-S stripe and TWIN CAM 16 off
    { "NFSU2_COROLLA_STICKERS", "CorollaStickers", "1" },
};
const int OptCount = int(sizeof(Opts) / sizeof(Opts[0]));
std::string s_values[OptCount];
bool s_haveIni = false;
bool s_roamLive = false;   // free roam with others started (freeroam::frame)

void trim(std::string& s)
{
    // a comment after the value: ';' or '#' at the start or after a blank (as on PC: "Team#1" stays a name)
    for (size_t i = 0; i < s.size(); ++i)
        if ((s[i] == ';' || s[i] == '#') && (i == 0 || s[i - 1] == ' ' || s[i - 1] == '\t'))
        {
            s.resize(i);
            break;
        }
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == ' ' || s[a] == '\t'))
        ++a;
    while (b > a && (s[b - 1] == ' ' || s[b - 1] == '\t' || s[b - 1] == '\r' || s[b - 1] == '\n'))
        --b;
    s = s.substr(a, b - a);
}

// [FreeRoam] of the .ini, as GetPrivateProfileString reads it
void loadIni()
{
    for (int i = 0; i < OptCount; ++i)
        s_values[i] = Opts[i].def;
    FILE* f = fopen(IniPath, "r");
    if (!f)
        return;
    s_haveIni = true;
    char line[512];
    bool inSection = false;
    while (fgets(line, sizeof(line), f))
    {
        std::string l = line;
        size_t a = 0;
        while (a < l.size() && (l[a] == ' ' || l[a] == '\t'))
            ++a;
        if (a >= l.size() || l[a] == ';' || l[a] == '#')
            continue;
        if (l[a] == '[')
        {
            const size_t e = l.find(']', a);
            inSection = e != std::string::npos && !strcasecmp(l.substr(a + 1, e - a - 1).c_str(), "FreeRoam");
            continue;
        }
        const size_t eq = l.find('=');
        if (!inSection || eq == std::string::npos)
            continue;
        std::string key = l.substr(a, eq - a), value = l.substr(eq + 1);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t'))
            key.pop_back();
        trim(value);
        for (int i = 0; i < OptCount; ++i)
            if (!strcasecmp(key.c_str(), Opts[i].key))
                s_values[i] = value;
    }
    fclose(f);
}

// one key of [FreeRoam], read from the file now: for the link's thread, which may connect before free roam's first
// frame reads the .ini (the LAN menu), and never touches s_values
std::string iniValue(const char* want)
{
    std::string out;
    FILE* f = fopen(IniPath, "r");
    if (!f)
        return out;
    char line[1024];
    bool inSection = false;
    while (fgets(line, sizeof(line), f))
    {
        std::string l = line;
        size_t a = 0;
        while (a < l.size() && (l[a] == ' ' || l[a] == '\t'))
            ++a;
        if (a >= l.size() || l[a] == ';' || l[a] == '#')
            continue;
        if (l[a] == '[')
        {
            const size_t e = l.find(']', a);
            inSection = e != std::string::npos && !strcasecmp(l.substr(a + 1, e - a - 1).c_str(), "FreeRoam");
            continue;
        }
        const size_t eq = l.find('=');
        if (!inSection || eq == std::string::npos)
            continue;
        std::string key = l.substr(a, eq - a), value = l.substr(eq + 1);
        while (!key.empty() && (key.back() == ' ' || key.back() == '\t'))
            key.pop_back();
        if (strcasecmp(key.c_str(), want))
            continue;
        trim(value);
        out = value;
    }
    fclose(f);
    return out;
}

FILE* s_log = nullptr;
long s_frame = 0;
win32::WinApplication* s_app = nullptr;
x86::CPU* s_cpu = nullptr;
// the trip's CPU (mp/cpu.h: 9 registers, never run) and whether its buttons are held now
uint32_t s_tripRegs[16];
bool s_padHeld = false;

bool optOn(const char* v)
{
    return v && *v && strcmp(v, "0") && strcasecmp(v, "off") && strcasecmp(v, "no") && strcasecmp(v, "false");
}

}

extern "C"
{

// Vita Settings changed a row read where it is used (options_menu.cpp applyLive): its .ini key's value now
extern "C" void roam_host_opt_set(const char* key, const char* value)
{
    for (int i = 0; i < OptCount; ++i)
        if (!strcmp(Opts[i].key, key))
            s_values[i] = value ? value : "";
}

const char* roam_opt(const char* name)
{
    for (int i = 0; i < OptCount; ++i)
        if (!strcmp(Opts[i].name, name))
            return s_values[i].empty() ? nullptr : s_values[i].c_str();
    return nullptr;   // the PC plugin's test aids come from its environment: none here
}

// The network thread's lines wait here until it has let go of roam_plat_lock (roam_host_net_idle): a line written
// with the lock held stalled the game thread behind the memory card for 0.4 to 0.8 s while the city streamed
// (2026-11-26: LEAVE/JOIN lines, the virtual LAN's stats, then "lock 733 ms").
static SceUID s_netThread = -1;
static pthread_mutex_t s_qLock = PTHREAD_MUTEX_INITIALIZER;
static char s_q[16384];
static size_t s_qn;

// NFSU2FreeRoam.log's lines wait here and a thread of their own writes them about once a second, so the game's thread
// never waits on the memory card for this log. Before (to test38) the game's thread wrote them through a FILE: its
// buffer went to the card every kilobyte or so, and each second's fflush too, from whichever thread logged; with a
// line or two per frame (the stance's render info lines) that was a card write every few frames while the city
// streamed from the same card. A full buffer drops lines (counted) rather than wait.
static pthread_mutex_t s_fileLock = PTHREAD_MUTEX_INITIALIZER;
static char s_fileBuf[64 * 1024];
static size_t s_fileN;
static unsigned s_fileDropped;
static pf::Semaphore* s_fileSignal = nullptr;

static int roam_log_writer(void*)
{
    static char out[sizeof(s_fileBuf)];
    for (;;)
    {
        s_fileSignal->waitFor(1000);
        pthread_mutex_lock(&s_fileLock);
        const size_t n = s_fileN;
        memcpy(out, s_fileBuf, n);
        s_fileN = 0;
        const unsigned dropped = s_fileDropped;
        s_fileDropped = 0;
        pthread_mutex_unlock(&s_fileLock);
        if (!n && !dropped)
            continue;
        fwrite(out, 1, n, s_log);
        if (dropped)
            fprintf(s_log, "[roam] (%u lines not written here: this log's buffer was full)\n", dropped);
        fflush(s_log);
    }
    return 0;
}

static void roam_write_line(const char* line)
{
    // the game's thread and the network thread both log: one line at a time
    static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;
    pthread_mutex_lock(&s_lock);
    pf::logInfo("%s", line);
    if (!s_log && optOn(roam_opt("NFSU2_ROAM_LOG")))
    {
        s_log = fopen(LogPath, "w");
        if (s_log)
        {
            // below the game's thread (160), off its core
            s_fileSignal = new pf::Semaphore("roam_log", 0);
            pf::Thread* writer = new pf::Thread("roam_log", roam_log_writer, nullptr, 190, 16 * 1024,
                                                pf::Thread::Cpu1 | pf::Thread::Cpu2);
            writer->start();
        }
    }
    if (s_log)
    {
        const size_t n = strlen(line);
        bool wake = false;
        pthread_mutex_lock(&s_fileLock);
        if (s_fileN + n + 1 <= sizeof(s_fileBuf))
        {
            memcpy(s_fileBuf + s_fileN, line, n);
            s_fileBuf[s_fileN + n] = '\n';
            s_fileN += n + 1;
            wake = s_fileN > sizeof(s_fileBuf) / 2;
        }
        else
            ++s_fileDropped;
        pthread_mutex_unlock(&s_fileLock);
        if (wake)
            s_fileSignal->post();
    }
    pthread_mutex_unlock(&s_lock);
}

void roam_log(const char* fmt, ...)
{
    char line[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    size_t n = strlen(line);
    while (n && line[n - 1] == '\n')
        line[--n] = 0;
    if (s_netThread >= 0 && sceKernelGetThreadId() == s_netThread)
    {
        pthread_mutex_lock(&s_qLock);
        const bool fits = s_qn + n + 1 <= sizeof(s_q);
        if (fits)
        {
            memcpy(s_q + s_qn, line, n + 1);
            s_qn += n + 1;
        }
        pthread_mutex_unlock(&s_qLock);
        if (fits)
            return;
    }
    roam_write_line(line);
}

// roam_web.c's network thread, roam_plat_lock let go: its lines written now
extern "C" void roam_host_net_idle(void)
{
    static char batch[sizeof(s_q)];
    pthread_mutex_lock(&s_qLock);
    const size_t n = s_qn;
    memcpy(batch, s_q, n);
    s_qn = 0;
    pthread_mutex_unlock(&s_qLock);
    for (size_t at = 0; at < n; at += strlen(batch + at) + 1)
        roam_write_line(batch + at);
}

// Free roam's friends, as nfsu2.xyz's page does them (web/src/app/friends.ts FriendPrompt): two cars nose to nose for
// 3 s (roam_game.c bump_*) ask the server what that player is to us ("can"), the answer shows after its name over its
// car, and the friend button (the quick chat button + Triangle) sends the request ("add"), or accepts one. The server
// keeps the lists, for claimed names only (revived_passphrase).
struct FriendPrompt
{
    uint32_t id = 0;            // the player's session id (its name tag)
    std::string name;           // the name over its car
    std::string claimed;        // the server's name for it (its "can" answer)
    std::string st;             // "wait", or the server's word: new, asked, asks, friends, claim, theirs, far, full
    uint64_t until = 0;         // shown until (us); 0 while the noses touch
};
pthread_mutex_t s_friendLock = PTHREAD_MUTEX_INITIALIZER;
FriendPrompt s_friend;
const uint64_t FriendStayUs = 4000000;   // after the cars part, or after an answer

uint64_t nowUs()
{
    return sceKernelGetProcessTimeWide();
}

// a string or number field of the game's small JSON line ({"id":12,"name":"Bravo","on":1})
std::string jsonField(const char* json, const char* key)
{
    const std::string k = std::string("\"") + key + "\":";
    const char* p = strstr(json, k.c_str());
    if (!p)
        return "";
    p += k.size();
    std::string v;
    if (*p == '"')
    {
        for (++p; *p && *p != '"'; ++p)
        {
            if (*p == '\\' && p[1])
                ++p;
            v += *p;
        }
        return v;
    }
    while (*p && *p != ',' && *p != '}')
        v += *p++;
    return v;
}

std::string jsonText(const std::string& s)
{
    std::string o = "\"";
    for (char ch : s)
    {
        if (ch == '"' || ch == '\\')
            o += '\\';
        o += uint8_t(ch) < 0x20 ? ' ' : ch;
    }
    return o + "\"";
}

const char* friendKeys()
{
    switch (win32::controls::quickChatButton())
    {
    case win32::controls::DpadUp:   return "hold Up + Triangle";
    case win32::controls::Triangle: return "hold Triangle + Down";
    case -1:                        return "Select + R";
    default:                        return "hold Down + Triangle";
    }
}

void friendAdd()
{
    std::string msg;
    pthread_mutex_lock(&s_friendLock);
    const bool can = s_friend.id && (s_friend.st == "new" || s_friend.st == "asks")
                     && (!s_friend.until || nowUs() < s_friend.until);
    if (can)
    {
        msg = "{\"t\":\"friend\",\"op\":\"add\",\"name\":"
              + jsonText(s_friend.claimed.empty() ? s_friend.name : s_friend.claimed) + "}";
        s_friend.st = "wait";
    }
    pthread_mutex_unlock(&s_friendLock);
    if (can)
    {
        revived_link_control_send(msg.c_str());
        roam_log("[roam] friends: asked to add %s", jsonField(msg.c_str(), "name").c_str());
    }
}

bool sameName(const std::string& a, const std::string& b)
{
    return !a.empty() && !strcasecmp(a.c_str(), b.c_str());
}

// Quick chat on the Vita: while driving in free roam the chat button is taken (controls::setQuickChatLive), and a
// phrase button pressed with it (Gamepad::takeSayChord) says its slot's phrase.
void roam_host_say_live(int live)
{
    if (live)
        win32::controls::setQuickChatLive(pf::ticksUs());
}


static const char* inputName(win32::controls::Input input)
{
    using namespace win32::controls;
    switch (input)
    {
    case Cross: return "X";
    case Circle: return "O";
    case Square: return "Square";
    case Triangle: return "Triangle";
    case R: return "R";
    case DpadUp: return "Up";
    case DpadDown: return "Down";
    case DpadLeft: return "Left";
    case DpadRight: return "Right";
    default: return "?";
    }
}

// Quick chat's layout (QuickChatPhrases, QuickChatGroups): sixteen phrase numbers, slot = group * 4 + place, and
// the four groups' categories (ROAM_PHRASE_CAT_IDS); missing or not sixteen good numbers, nfsu2.xyz's default
// (phrases.ts DEFAULT_PHRASES, DEFAULT_GROUPS): the first fifteen and the countdown, Hi, Reply, Drive, Race.
static int s_layout[16];
static int s_groups[4];
static bool s_layoutRead = false;

static int phraseCategory(const char* name)
{
    for (int c = 0; c < ROAM_PHRASE_CATS; ++c)
        if (!strcasecmp(name, ROAM_PHRASE_CAT_IDS[c]) || !strcasecmp(name, ROAM_PHRASE_CAT_NAMES[c]))
            return c;
    return -1;
}

// a list joined by commas (or blanks) into its words
static std::vector<std::string> listWords(const char* v)
{
    std::vector<std::string> out;
    std::string cur;
    for (const char* p = v ? v : ""; ; ++p)
    {
        if (!*p || *p == ',' || *p == ' ' || *p == '\t')
        {
            if (!cur.empty())
                out.push_back(cur);
            cur.clear();
            if (!*p)
                break;
        }
        else
            cur += *p;
    }
    return out;
}

static void readLayout()
{
    if (s_layoutRead)
        return;
    s_layoutRead = true;
    for (int i = 0; i < 16; ++i)
        s_layout[i] = i < 15 ? i : 152;
    static const int Groups[4] = { 0, 1, 4, 6 };   // hi, reply, drive, race
    memcpy(s_groups, Groups, sizeof(Groups));
    const std::vector<std::string> nums = listWords(roam_opt("NFSU2_ROAM_SAYS"));
    bool good = nums.size() == 16;
    for (size_t i = 0; good && i < nums.size(); ++i)
    {
        char* end = nullptr;
        const long n = strtol(nums[i].c_str(), &end, 10);
        good = end && !*end && n >= 0 && n < ROAM_PHRASE_N;
    }
    if (good)
        for (int i = 0; i < 16; ++i)
            s_layout[i] = atoi(nums[size_t(i)].c_str());
    const std::vector<std::string> names = listWords(roam_opt("NFSU2_ROAM_SAY_GROUPS"));
    bool named = names.size() == 4;
    for (size_t i = 0; named && i < 4; ++i)
        named = phraseCategory(names[i].c_str()) >= 0;
    if (named)
        for (int i = 0; i < 4; ++i)
            s_groups[i] = phraseCategory(names[size_t(i)].c_str());
    roam_log("[roam] quick chat: %s phrases, %s groups", good ? "own" : "default", named ? "own" : "default");
}

static int slotPhrase(int slot)
{
    readLayout();
    return slot >= 0 && slot < 16 ? s_layout[slot] : -1;
}

static const char* groupName(int g)
{
    readLayout();
    return g >= 0 && g < 4 ? ROAM_PHRASE_CAT_NAMES[s_groups[g]] : "";
}

// The line at the top of free roam's HUD (roam_game.c du_hud): quick chat's choices while its button is held (after
// 0.2 s, so that a tap passed on to the game shows nothing), then the phrase said for 2 s; 1 when there is one.
// roam_web.c's network thread, at its start: above the game's main thread (160), so that the game thread never waits
// on roam_plat_lock while the thread holding it is kept off the core (the Vita, 2026-11-23: waits of 75 to 220 ms).
// It sleeps between its 10 ms ticks and datagrams.
void roam_host_net_thread(void)
{
    s_netThread = sceKernelGetThreadId();
    if (pf::Thread::setCurrentPriority(150))
        pf::logInfo("roam: network thread priority 150");
}

// This thread's time on a CPU (its run clock, us): roam_game.c's slow frames and steps say how much of them waited.
uint64_t roam_host_run_us(void)
{
    SceKernelThreadInfo info;
    memset(&info, 0, sizeof info);
    info.size = sizeof info;
    if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0)
        return 0;
    return info.runClocks;
}

// ---- quick chat's menu, the chat log on the left and typed messages to friends (Jah 2026-12-01) -----------------
// The menu is a toggle (controls.cpp): its button opens it, the next press closes it. Its rows: the six phrases and
// Add friend, each after danos's glyph of its button ($BIND_* tokens: psprompt.cpp draws them in the text's colour);
// Select types a message. nfsu2.xyz delivers typed messages to friends only (nfsu2-web server-rs friends.rs, the
// browser's messages.ts): to the friend whose message came last, within ReplyUs, else the menu asks whom first
// ("Message who?", the friends list's first six on the phrase buttons). What is said near the player (quick chat)
// and the messages show in the log on the left (roam_game.c cl_panel), the player's name and the text, apart from the
// game's line at the top.
static const uint64_t ReplyUs = 120000000;
static const size_t MessageMax = 120;   // the server's PAGE_MSG_LEN
static pthread_mutex_t s_chatLock = PTHREAD_MUTEX_INITIALIZER;
struct ChatLine
{
    std::string name, text;
    int kind;               // ROAM_CHAT_*: 0 quick chat, 1 a friend's message, 2 the player's own, 3 a note
    uint64_t until;
};
static std::vector<ChatLine> s_chatLog;          // oldest first, at most ChatMax
static const size_t ChatMax = 6;
static std::vector<std::string> s_friendNames;   // the friends list (op "list"), asked for when the menu opens
static std::string s_replyTo;                    // whose message came last, and when
static uint64_t s_replyAt = 0;
static uint64_t s_listAskedAt = 0;
static bool s_pickFriend = false;                // the menu shows "Message who?"
static std::vector<std::string> s_pickNames;
static std::string s_typingTo;                   // the keyboard is up for a message to them
static uint64_t s_menuOpenSeen = 0;
static int s_messageId = 0;

static void chatAdd(const std::string& name, const std::string& text, int kind)
{
    const uint64_t now = pf::ticksUs();
    uint64_t ms = 8000;
    if (kind == 1 || kind == 2)
        ms = std::min<uint64_t>(15000, 8000 + 60 * text.size());
    pthread_mutex_lock(&s_chatLock);
    s_chatLog.push_back({ name, text, kind, now + ms * 1000 });
    while (s_chatLog.size() > ChatMax)
        s_chatLog.erase(s_chatLog.begin());
    pthread_mutex_unlock(&s_chatLock);
}

static const char* bindToken(win32::controls::Input input)
{
    using namespace win32::controls;
    switch (input)
    {
    case Cross: return "$BIND_CROSS$";
    case Circle: return "$BIND_CIRCLE$";
    case Square: return "$BIND_SQUARE$";
    case Triangle: return "$BIND_TRIANGLE$";
    case L: return "$BIND_L$";
    case R: return "$BIND_R$";
    case DpadUp: return "$BIND_DPAD_UP$";
    case DpadDown: return "$BIND_DPAD_DOWN$";
    case DpadLeft: return "$BIND_DPAD_LEFT$";
    case DpadRight: return "$BIND_DPAD_RIGHT$";
    default: return inputName(input);
    }
}

static void askFriendList(uint64_t now)
{
    if (s_listAskedAt && now - s_listAskedAt < 20000000)
        return;
    s_listAskedAt = now ? now : 1;
    revived_link_control_send("{\"t\":\"friend\",\"op\":\"list\"}");
}

// The menu's rows for roam_game.c's box under the Bank (qc_panel): the title, each row's glyph token and text, and
// the hint under them; their count, 0 when the menu is closed.
int roam_host_chat_menu(const char** title, const char** keys, const char** texts, int max, char* hint, int hintSize)
{
    if (!optOn(roam_opt("NFSU2_ROAM_SAY")))
        return 0;
    const uint64_t now = pf::ticksUs(), open = win32::controls::quickChatHeldSince();
    if (!open)
    {
        s_pickFriend = false;
        win32::controls::setQuickChatPicker(s_pickFriend);
        s_menuOpenSeen = 0;
        return 0;
    }
    if (open != s_menuOpenSeen)
    {
        s_menuOpenSeen = open;
        s_pickFriend = false;
        win32::controls::setQuickChatPicker(s_pickFriend);
        askFriendList(now);
    }
    using namespace win32::controls;
    const int button = quickChatButton();
    const char* close = button >= 0 ? bindToken(Input(button)) : "Select";
    static const char* const Modes[] = { "toggle", "hold" };
    const bool holdMode = pf::Config::getChoice("quick_chat_mode", Modes, 2, 0) == 1;
    int n = 0;
    if (button < 0)
    {
        // Select's chords: slots 1-6 (the first group and two of the second) and Add friend, as before
        Input slots[7];
        quickChatSlots(slots);
        if (s_pickFriend)
        {
            *title = "MESSAGE WHO?";
            for (int i = 0; i < 4 && i < int(s_pickNames.size()) && n < max; ++i, ++n)
            {
                keys[n] = bindToken(slots[i]);
                texts[n] = s_pickNames[size_t(i)].c_str();
            }
        }
        else
        {
            *title = "QUICK CHAT";
            for (int i = 0; i < 7 && n < max; ++i)
            {
                const char* text = i == 6 ? "Add friend" : roam_game_phrase(slotPhrase(i));
                if (!text)
                    continue;
                keys[n] = bindToken(slots[i]);
                texts[n] = text;
                ++n;
            }
        }
        snprintf(hint, size_t(hintSize), "Let go of Select to close");
        return n;
    }
    QuickChatKeys k;
    quickChatKeys(&k);
    const int group = quickChatGroup();
    static char s_title[24];
    if (s_pickFriend)
    {
        *title = "MESSAGE WHO?";
        for (int d = 0; d < 4 && d < int(s_pickNames.size()) && n < max; ++d, ++n)
        {
            keys[n] = bindToken(k.dir[d]);
            texts[n] = s_pickNames[size_t(d)].c_str();
        }
    }
    else if (group < 0)
    {
        // the four groups, then Add friend
        *title = "QUICK CHAT";
        for (int d = 0; d < 4 && n < max; ++d, ++n)
        {
            keys[n] = bindToken(k.dir[d]);
            texts[n] = groupName(d);
        }
        if (n < max)
        {
            keys[n] = bindToken(k.addFriend);
            texts[n] = "Add friend";
            ++n;
        }
    }
    else
    {
        // the group open: its four phrases on the same keys
        const char* name = groupName(group);
        size_t c = 0;
        for (; name[c] && c + 1 < sizeof s_title; ++c)
            s_title[c] = char(name[c] >= 'a' && name[c] <= 'z' ? name[c] - 32 : name[c]);
        s_title[c] = 0;
        *title = s_title;
        for (int d = 0; d < 4 && n < max; ++d)
        {
            const char* text = roam_game_phrase(slotPhrase(group * 4 + d));
            if (!text)
                continue;
            keys[n] = bindToken(k.dir[d]);
            texts[n] = text;
            ++n;
        }
        snprintf(hint, size_t(hintSize), "%s Back     %s Close", bindToken(k.back), close);
        return n;
    }
    if (holdMode)
        snprintf(hint, size_t(hintSize), "Let go to close     $BIND_SELECT$ Message");
    else
        snprintf(hint, size_t(hintSize), "%s Close     $BIND_SELECT$ Message", close);
    return n;
}

// The log's lines for roam_game.c's box on the left (cl_panel), oldest first: name, text and kind; their count.
int roam_host_chat_log(char (*names)[24], char (*texts)[124], int* kinds, int max)
{
    const uint64_t now = pf::ticksUs();
    pthread_mutex_lock(&s_chatLock);
    while (!s_chatLog.empty() && s_chatLog.front().until <= now)
        s_chatLog.erase(s_chatLog.begin());
    int n = 0;
    const size_t first = s_chatLog.size() > size_t(max) ? s_chatLog.size() - size_t(max) : 0;
    for (size_t i = first; i < s_chatLog.size(); ++i, ++n)
    {
        snprintf(names[n], 24, "%s", s_chatLog[i].name.c_str());
        snprintf(texts[n], 124, "%s", s_chatLog[i].text.c_str());
        kinds[n] = s_chatLog[i].kind;
    }
    pthread_mutex_unlock(&s_chatLock);
    return n;
}

// roam_web.c roam_plat_said: a phrase said near the player, or the player's own ({"id","name","p","me"...})
void roam_host_said(const char* json)
{
    const std::string p = jsonField(json, "p"), me = jsonField(json, "me"), no = jsonField(json, "no");
    const char* text = p.empty() ? nullptr : roam_game_phrase(atoi(p.c_str()));
    if (!text || no == "1")
        return;
    chatAdd(me == "1" ? "You" : jsonField(json, "name"), text, me == "1" ? 2 : 0);
}

// friends' messages kept for the phone's Inbox (phone_vita.c), oldest first, under s_chatLock
struct Mail
{
    std::string from, body;
    uint32_t id;
    bool read;
};
static const size_t MailMax = 20;
static std::vector<Mail> s_mail;
static uint32_t s_mailId;

// the phone's Inbox: message i (0 the newest): its sender, text, id and whether it was seen; 0 past the last
extern "C" int roam_host_mail(int i, char* from, int fromSize, char* body, int bodySize, uint32_t* id, int* read)
{
    pthread_mutex_lock(&s_chatLock);
    const bool ok = i >= 0 && size_t(i) < s_mail.size();
    if (ok)
    {
        const Mail& m = s_mail[s_mail.size() - 1 - size_t(i)];
        snprintf(from, size_t(fromSize), "%s", m.from.c_str());
        snprintf(body, size_t(bodySize), "%s", m.body.c_str());
        *id = m.id;
        *read = m.read;
    }
    pthread_mutex_unlock(&s_chatLock);
    return ok;
}
// ...all seen (the Inbox showed them), and one deleted (Square)
extern "C" void roam_host_mail_seen(void)
{
    pthread_mutex_lock(&s_chatLock);
    for (Mail& m : s_mail)
        m.read = true;
    pthread_mutex_unlock(&s_chatLock);
}
extern "C" void roam_host_mail_drop(uint32_t id)
{
    pthread_mutex_lock(&s_chatLock);
    for (size_t i = 0; i < s_mail.size(); ++i)
        if (s_mail[i].id == id)
        {
            s_mail.erase(s_mail.begin() + long(i));
            break;
        }
    pthread_mutex_unlock(&s_chatLock);
}

// revived_link.cpp: a friend's typed message (one that waited comes with the list)
void roam_host_friend_mail(const char* from, const char* body)
{
    if (!from || !*from || !body || !*body)
        return;
    chatAdd(from, body, 1);
    pthread_mutex_lock(&s_chatLock);
    s_replyTo = from;
    s_replyAt = pf::ticksUs();
    s_mail.push_back({ from, body, ++s_mailId, false });
    while (s_mail.size() > MailMax)
        s_mail.erase(s_mail.begin());
    pthread_mutex_unlock(&s_chatLock);
    roam_log("[roam] chat: a message from %s (%u characters)", from, unsigned(strlen(body)));
}

void roam_host_friend_list(const char* names)
{
    std::vector<std::string> list;
    std::string cur;
    for (const char* p = names; p && *p; ++p)
    {
        if (*p == '\n')
        {
            if (!cur.empty())
                list.push_back(cur);
            cur.clear();
        }
        else
            cur += *p;
    }
    if (!cur.empty())
        list.push_back(cur);
    pthread_mutex_lock(&s_chatLock);
    s_friendNames = list;
    pthread_mutex_unlock(&s_chatLock);
    roam_log("[roam] chat: %u friend(s) listed", unsigned(list.size()));
}

// The keyboard for a message to name (the menu closes); false when it could not open.
static bool startMessage(const std::string& name)
{
    char title[64];
    snprintf(title, sizeof title, "Message %s", name.c_str());
    win32::controls::closeQuickChat();
    s_pickFriend = false;
    win32::controls::setQuickChatPicker(s_pickFriend);
    if (!win32::Gamepad::requestText(title, "", uint32_t(MessageMax), false))
    {
        chatAdd("", "The keyboard is busy: try again", 3);
        return false;
    }
    s_typingTo = name;
    roam_log("[roam] chat: the keyboard opens for a message to %s", name.c_str());
    return true;
}

// Select with the menu open: a reply to the last message, the one friend, else "Message who?".
static void chatText()
{
    const uint64_t now = pf::ticksUs();
    pthread_mutex_lock(&s_chatLock);
    const std::string reply = s_replyAt && now - s_replyAt < ReplyUs ? s_replyTo : std::string();
    const std::vector<std::string> friends = s_friendNames;
    pthread_mutex_unlock(&s_chatLock);
    if (!reply.empty())
        startMessage(reply);
    else if (friends.size() == 1)
        startMessage(friends[0]);
    else if (friends.empty())
    {
        askFriendList(0);
        chatAdd("", "Typed messages go to friends: add one first (nose to nose, then Add friend)", 3);
        win32::controls::closeQuickChat();
    }
    else
    {
        s_pickNames.assign(friends.begin(), friends.begin() + long(std::min<size_t>(4, friends.size())));
        s_pickFriend = true;
        win32::controls::setQuickChatPicker(s_pickFriend);
    }
}

// The keyboard's answer: the message goes ({"t":"friend","op":"msg"}; the server's answer comes to roam_host_friend)
static void messageFrame()
{
    if (s_typingTo.empty())
        return;
    char text[pf::ime::MaxTextLength + 1];
    const win32::Gamepad::TextResult r = win32::Gamepad::takeText(text, sizeof text);
    if (r == win32::Gamepad::TextPending || r == win32::Gamepad::TextNone)
        return;
    const std::string to = s_typingTo;
    s_typingTo.clear();
    std::string body = text;
    while (!body.empty() && (body.back() == ' ' || body.back() == '\n'))
        body.pop_back();
    if (r != win32::Gamepad::TextConfirmed || body.empty())
        return;
    if (body.size() > MessageMax)
        body.resize(MessageMax);
    const std::string msg = "{\"t\":\"friend\",\"op\":\"msg\",\"name\":" + jsonText(to) + ",\"body\":" + jsonText(body)
                            + ",\"id\":\"v" + std::to_string(++s_messageId) + "\"}";
    revived_link_control_send(msg.c_str());
    chatAdd("You", body, 2);
    roam_log("[roam] chat: a message to %s (%u characters)", to.c_str(), unsigned(body.size()));
}

// phone_vita.c (the phone's Friends page): the friends list as the server last sent it (asked again at most every
// 20 s), and a typed message to one of them (Square on their row)
extern "C" int roam_host_friend_names(char (*out)[33], int max)
{
    askFriendList(pf::ticksUs());
    pthread_mutex_lock(&s_chatLock);
    int n = 0;
    for (const std::string& f : s_friendNames)
    {
        if (n >= max)
            break;
        snprintf(out[n++], 33, "%s", f.c_str());
    }
    pthread_mutex_unlock(&s_chatLock);
    return n;
}

extern "C" int roam_host_message_to(const char* name)
{
    return name && *name && startMessage(name) ? 1 : 0;
}

// The phone's Triangle on a player (phone_vita.c): an invite to the race lobby we host ({"t":"friend","op":"invite"},
// as nfsu2.xyz's Friends menu sends it; the server's answer comes to roam_host_friend), and a friend's invite to theirs
// ({"op":"invite"} with its lobby: roam_host_friend_invite), taken by Cross on their row of the phone's Friends.
extern "C" int roam_game_phone_hosted(char* kind, int n, int* stage);
static const uint64_t InviteUs = 60000000;   // an invite stays on their row this long (nfsu2.xyz: its line's time)
struct Invite { std::string name; uint32_t host = 0, lobby = 0, race = 0; uint64_t until = 0; };
static Invite s_invite;
extern "C" int roam_host_invite(const char* name)
{
    if (!name || !*name)
        return 0;
    char kind[32];
    int stage = 0;
    if (!roam_game_phone_hosted(kind, sizeof kind, &stage))
    {
        chatAdd("", "Open a race lobby first, then invite", 3);
        return 0;
    }
    const std::string msg = "{\"t\":\"friend\",\"op\":\"invite\",\"name\":" + jsonText(name) + ",\"kind\":" + jsonText(kind)
                            + ",\"stage\":" + std::to_string(stage) + "}";
    revived_link_control_send(msg.c_str());
    roam_log("[roam] friends: inviting %s to our %s", name, kind);
    return 1;
}
extern "C" void roam_host_friend_invite(const char* name, uint32_t host, uint32_t lobby, uint32_t race, const char* kind,
                                        int n, int max)
{
    if (!name || !*name || !host || !lobby || !race)
        return;
    pthread_mutex_lock(&s_friendLock);
    s_invite.name = name;
    s_invite.host = host;
    s_invite.lobby = lobby;
    s_invite.race = race;
    s_invite.until = nowUs() + InviteUs;
    pthread_mutex_unlock(&s_friendLock);
    char line[128];
    snprintf(line, sizeof line, "%s invites you to their %s (%d/%d): phone, Friends, Cross on their name", name,
             kind && *kind ? kind : "race", n, max);
    chatAdd("", line, 3);
    roam_log("[roam] friends: %s invites us to lobby %08x", name, unsigned(lobby));
}
// the phone's lines in the chat log (phone_vita.c: why Go to or Host could not), and how Remove and Block went
// (revived_link.cpp's request thread)
extern "C" void roam_host_chat_note(const char* text)
{
    if (text && *text)
        chatAdd("", text, 3);
}
extern "C" void roam_host_friend_done(const char* text)
{
    roam_host_chat_note(text);
    askFriendList(0);   // (the Friends page from the lists after it)
}
extern "C" int roam_host_invite_of(const char* name, uint32_t* host, uint32_t* lobby, uint32_t* race)
{
    pthread_mutex_lock(&s_friendLock);
    const bool live = s_invite.until && nowUs() < s_invite.until && sameName(name, s_invite.name.c_str());
    if (live)
    {
        *host = s_invite.host;
        *lobby = s_invite.lobby;
        *race = s_invite.race;
    }
    pthread_mutex_unlock(&s_friendLock);
    return live ? 1 : 0;
}

// ---- notices: the page's lines over the game (a player joined free roam, left, went into a race; a lobby nearby)
// nfsu2.xyz's page shows them in a log on the left; here each takes the HUD's top line for NoticeUs, one after the
// other, when quick chat and the races and outruns have nothing to say there. They come from the link's thread.
static const uint64_t NoticeUs = 4000000;
static const int NoticeMax = 6;
static pthread_mutex_t s_noticeLock = PTHREAD_MUTEX_INITIALIZER;
static const uint64_t NoticeStaleUs = 15000000;   // one that waited longer (menus, a shop) is old news
static char s_notices[NoticeMax][96];
static uint64_t s_noticeAt[NoticeMax];
static int s_noticeHead = 0, s_noticeCount = 0;
static uint64_t s_noticeSince = 0;   // when the line on screen now came up (0: none yet)

extern "C" void roam_host_notice(const char* text)
{
    if (!text || !*text)
        return;
    char line[96];
    if (text[0] == '\x1e')
    {
        // a hint by its id, worded as the page words it
        if (strcmp(text + 1, "ghost"))
            return;
        snprintf(line, sizeof(line), "New players drive out of here: Ghost mode (Vita Settings) lets you pass through");
    }
    else
        snprintf(line, sizeof(line), "%s", text);
    pthread_mutex_lock(&s_noticeLock);
    if (s_noticeCount == NoticeMax)   // the oldest waiting goes
    {
        s_noticeHead = (s_noticeHead + 1) % NoticeMax;
        --s_noticeCount;
    }
    const int at = (s_noticeHead + s_noticeCount) % NoticeMax;
    snprintf(s_notices[at], sizeof(s_notices[0]), "%s", line);
    s_noticeAt[at] = pf::ticksUs();
    if (!s_noticeCount)
        s_noticeSince = 0;
    ++s_noticeCount;
    pthread_mutex_unlock(&s_noticeLock);
}

static int noticeLine(char* tx, int n, uint64_t now)
{
    pthread_mutex_lock(&s_noticeLock);
    while (s_noticeCount && s_noticeSince && now - s_noticeSince >= NoticeUs)
    {
        s_noticeHead = (s_noticeHead + 1) % NoticeMax;
        s_noticeSince = --s_noticeCount ? now : 0;
    }
    while (s_noticeCount && !s_noticeSince && now - s_noticeAt[s_noticeHead] >= NoticeStaleUs)
    {
        s_noticeHead = (s_noticeHead + 1) % NoticeMax;
        --s_noticeCount;
    }
    int shown = 0;
    if (s_noticeCount)
    {
        if (!s_noticeSince)
            s_noticeSince = now;
        snprintf(tx, size_t(n), "%s", s_notices[s_noticeHead]);
        shown = 1;
    }
    pthread_mutex_unlock(&s_noticeLock);
    return shown;
}

int roam_host_hud_line(char* tx, int n)
{
    // (quick chat's menu is its box under the Bank, what was said is in the log on the left: nothing here now)
    (void)tx;
    (void)n;
    return 0;
}

// the players this one blocks (.ini Blocked: names as they show over cars, joined by commas, up to 32), for the
// switch's hello (revived_link.cpp): the server's free-roam hub then links none of them with us, so neither sees the
// other's car, name, quick chat, outrun or race lobby. Taken at each connection.
extern "C" int roam_host_blocked(char names[][25], int max)
{
    const std::string list = iniValue("Blocked");
    int n = 0;
    size_t at = 0;
    while (at <= list.size() && n < max)
    {
        size_t end = list.find(',', at);
        if (end == std::string::npos)
            end = list.size();
        std::string name;
        for (size_t i = at; i < end; ++i)
            if (list[i] >= ' ' && list[i] <= '~')
                name += list[i];
        trim(name);
        if (name.size() > 24)
            name.resize(24);
        if (!name.empty())
            snprintf(names[n++], 25, "%s", name.c_str());
        at = end + 1;
    }
    return n;
}

// one key of the .ini's [FreeRoam] as the file has it now (stance_vita.c: Vita Settings may change it while playing)
int roam_host_ini_value(const char* key, char* out, int n)
{
    if (!out || n <= 0)
        return 0;
    const std::string v = iniValue(key);
    snprintf(out, size_t(n), "%s", v.c_str());
    return 1;
}

// stance_vita.c: a file beside a profile, in the save folder as the game makes it ("NFS Underground 2/<name>/"; the
// Vita's file system ignores case)
extern "C" int roam_host_profile_file(const char* profile, const char* file, char* out, int n)
{
    if (!profile || !profile[0] || !file || !out || n <= 0)
        return 0;
    const int w = snprintf(out, size_t(n), "%s/NFS Underground 2/%s/%s", pf::cloud::saveRoot().c_str(), profile, file);
    return w > 0 && w < n;
}

// showoff.c: Select + L presses since the last frame
int roam_host_showoff_presses(void)
{
    const int n = win32::controls::takeShowoffPresses();
    return n;
}

// drift.c: the drift button's presses since the last frame, taken in the world only (G_FLOW 6: elsewhere the button
// stays the game's)
int roam_win_committed(uint32_t a);
extern "C" int roam_game_hud_up(void);   // roam_game.c: free roam's HUD up, nothing over it
int roam_host_drift_presses(void)
{
    const uint32_t flow = 0x008654a4u;
    if (nfsu2_guest_base && roam_win_committed(flow) && *reinterpret_cast<uint32_t*>(nfsu2_guest_base + flow) == 6u
        && roam_game_hud_up())
        win32::controls::setDriftLive(pf::ticksUs());
    return win32::controls::takeDriftPresses();
}

// The race lobby panel's keys (roam/mp/mp_vita.c pad_lobby_offer, each frame while free roam's HUD is up): D-pad Up
// held for a new lobby, Down held for Friends only (controls::setLobbyKeys); the presses since the last frame, bit 0
// Left, bit 1 Down; and how far Down's hold towards Friends only is, 0..1 (-1 none), for the quick chat box's bar.
extern "C" void roam_host_lobby_keys(int up, int down, int left)
{
    win32::controls::setLobbyKeys(pf::ticksUs(), up != 0, down != 0, left != 0);
}

extern "C" int roam_host_lobby_take(void)
{
    return win32::controls::takeLobbyPresses();
}

extern "C" float roam_host_lobby_hold(void)
{
    const uint64_t held = win32::controls::lobbyDownHeldUs();
    return held ? float(double(held) / double(win32::controls::LobbyDownUs)) : -1.0f;
}

// The game's thread, as free roam's frame runs on it (showoff_hooks.cpp: drift mode's music natives change the
// switch only there)
static int s_gameThread = 0;
extern "C" int roam_vita_on_game_thread(void)
{
    return s_gameThread && pf::Thread::currentId() == s_gameThread;
}

// the HUD's top line when nothing else has one (roam_game.c du_hud): the next notice
extern "C" int roam_host_notice_line(char* tx, int n)
{
    return noticeLine(tx, n, pf::ticksUs());
}

int roam_host_say_pick(void)
{
    messageFrame();
    if (win32::Gamepad::takeChatText())
        chatText();
    const int slot = win32::Gamepad::takeSayChord();
    if (s_pickFriend)
    {
        // a name of "Message who?": on a direction (QuickChatPickName + d), or Select's chords' slots 1-4
        const int pick = slot >= win32::controls::QuickChatPickName ? slot - win32::controls::QuickChatPickName
                         : slot < 4 ? slot : -1;
        if (pick >= 0 && pick < int(s_pickNames.size()))
            startMessage(s_pickNames[size_t(pick)]);
        s_pickFriend = slot < 0 && win32::controls::quickChatHeldSince();
        win32::controls::setQuickChatPicker(s_pickFriend);
        return -1;
    }
    if (slot == win32::controls::QuickChatAddFriend)
    {
        friendAdd();
        return -1;
    }
    if (slot < 0 || slot >= win32::controls::QuickChatSlots)
        return -1;
    return slotPhrase(slot);
}

// roam_game.c bump_page through roam_web.c roam_plat_friend: the noses touch ("on":1) or parted ("on":0)
int roam_host_friend_bump(const char* json)
{
    const uint32_t id = uint32_t(strtoul(jsonField(json, "id").c_str(), nullptr, 10));
    const std::string name = jsonField(json, "name");
    const bool on = jsonField(json, "on") == "1";
    std::string ask;
    pthread_mutex_lock(&s_friendLock);
    if (on)
    {
        if (s_friend.id != id || (s_friend.until && nowUs() >= s_friend.until))
        {
            s_friend = FriendPrompt();
            s_friend.id = id;
            s_friend.name = name;
            s_friend.st = "wait";
            ask = "{\"t\":\"friend\",\"op\":\"can\",\"name\":" + jsonText(name) + "}";
        }
        s_friend.until = 0;
    }
    else if (s_friend.id == id)
        s_friend.until = nowUs() + FriendStayUs;
    pthread_mutex_unlock(&s_friendLock);
    if (!ask.empty())
        revived_link_control_send(ask.c_str());
    return 1;
}

// revived_link.cpp: the server's {"t":"friend",...}
void roam_host_friend(const char* op, const char* name, const char* st, const char* done)
{
    pthread_mutex_lock(&s_friendLock);
    const bool ours = s_friend.id && (sameName(name, s_friend.name) || sameName(name, s_friend.claimed)
                                      || s_friend.st == "wait");
    if (!strcmp(op, "can") && ours && *st)
    {
        s_friend.claimed = name;
        s_friend.st = st;
    }
    else if (!strcmp(op, "add") && ours && *done)
    {
        s_friend.st = !strcmp(done, "asked") ? "asked" : done;
        if (s_friend.until)
            s_friend.until = nowUs() + FriendStayUs;
    }
    else if ((!strcmp(op, "asks") || !strcmp(op, "friends")) && s_friend.id
             && (sameName(name, s_friend.name) || sameName(name, s_friend.claimed)))
        s_friend.st = op;
    pthread_mutex_unlock(&s_friendLock);
    if (!strcmp(op, "msg") && *done && strcmp(done, "sent"))
    {
        // a typed message's answer (friends.rs): kept waits for the friend (offline), the rest did not go
        char line[96];
        const char* why = !strcmp(done, "kept")  ? nullptr
                        : !strcmp(done, "none")  ? "not your friend"
                        : !strcmp(done, "off")   ? "they take no messages"
                        : !strcmp(done, "full")  ? "their inbox is full"
                        : !strcmp(done, "claim") ? "messages need a claimed name (passphrase)"
                        : !strcmp(done, "rate")  ? "too many at once"
                        : done;
        if (why)
            snprintf(line, sizeof line, "Message to %s not sent: %s", name, why);
        else
            snprintf(line, sizeof line, "%s is away: they get your message later", name);
        chatAdd("", line, 3);
    }
    if (!strcmp(op, "invite") && *done)
    {
        // our invite's answer (friends.rs "invite"), worded as nfsu2.xyz's
        char line[112];
        if (!strcmp(done, "sent"))
            snprintf(line, sizeof line, "Invite sent to %s", name);
        else if (!strcmp(done, "away"))
            snprintf(line, sizeof line, "%s isn't in free roam in your world now", name);
        else if (!strcmp(done, "nolobby"))
            snprintf(line, sizeof line, "Open a race lobby first, then invite");
        else if (!strcmp(done, "full"))
            snprintf(line, sizeof line, "Your race lobby is full");
        else if (!strcmp(done, "claim"))
            snprintf(line, sizeof line, "Claim your name (passphrase) to invite friends");
        else if (!strcmp(done, "rate"))
            snprintf(line, sizeof line, "Too many invites at once: try again in a moment");
        else
            snprintf(line, sizeof line, "%s can't be invited now", name);
        chatAdd("", line, 3);
    }
    if (!strcmp(op, "asks"))
        roam_log("[roam] friends: %s wants to be friends (nose to nose, then %s)", name, friendKeys());
    else if (!strcmp(op, "friends") || (!strcmp(op, "add") && !strcmp(done, "friends")))
        roam_log("[roam] friends: you and %s are friends now", name);
}

// roam_game.c's name tags: the note after the name of the player nose to nose with us
int roam_host_tag_note(uint32_t id, char* out, int n)
{
    pthread_mutex_lock(&s_friendLock);
    const bool live = s_friend.id == id && (!s_friend.until || nowUs() < s_friend.until);
    const std::string st = live ? s_friend.st : "";
    pthread_mutex_unlock(&s_friendLock);
    if (st.empty())
        return 0;
    char keys[48];
    snprintf(keys, sizeof keys, "%s", friendKeys());
    const char* text = st == "wait"    ? "..."
                     : st == "asked"   ? "friend request sent"
                     : st == "friends" ? "friends"
                     : st == "claim"   ? "friends need claimed names (passphrase)"
                     : st == "full"    ? "friends list full"
                     : st == "theirs" || st == "far" ? "can't add here"
                     : nullptr;
    if (st == "new")
        snprintf(out, size_t(n), "add friend: %s", keys);
    else if (st == "asks")
        snprintf(out, size_t(n), "wants to be friends: %s", keys);
    else if (text)
        snprintf(out, size_t(n), "%s", text);
    else
        snprintf(out, size_t(n), "%s", st.c_str());
    return 1;
}

int roam_win_committed(uint32_t a)
{
    return a >= 0x10000 && win32::MemMap::isGuestRange(a, 1);
}

// ---- sounds: horns between players (horn.c) and friends' engines, nitrous and hydraulics (carsfx.c) ----------------
// free roam has started here (its first frame read the .ini and found it on): only then is there anything to mix
static volatile int s_soundsLive = 0;

// the horn: horn_button held in free roam proper (controls.cpp), Horn not off
int roam_host_horn_held(void)
{
    // (asked each frame free roam's world runs, and only then: the button is the horn's while it is)
    const char* kind = roam_opt("NFSU2_ROAM_HORN");
    if (kind && !strcasecmp(kind, "off"))
        return 0;
    if (!roam_game_hud_up())   // (the World Map, the pause menu: the button is the game's)
        return 0;
    win32::controls::setHornLive(pf::ticksUs());
    return win32::controls::hornHeld() ? 1 : 0;
}

// the HORN touch button (roam_game.c hb_draw): 1 to draw it (Horn not off, free roam's HUD up), *lit while it honks
extern "C" int roam_host_horn_button(int* lit)
{
    const char* kind = roam_opt("NFSU2_ROAM_HORN");
    *lit = 0;
    if ((kind && !strcasecmp(kind, "off")) || !roam_game_hud_up() || !win32::controls::hornTouchOn())
        return 0;
    *lit = win32::controls::hornHeld() ? 1 : 0;
    return 1;
}

// The HORN touch button's picture (Jah 2026-12-01: "the shape of a horn"): an air horn pointing right with two sound
// waves, drawn here as a 64 x 64 white DXT3 texture (its alpha the shape, 4 x 4 samples a texel) and loaded as a
// texture pack of its own (controlspack, the game's chunk loader 0x577AB0) the first time free roam's HUD draws the
// button. roam_game.c hb_draw tints it red; 0 until loaded (it draws the old disc then).
static bool hornShape(float x, float y)
{
    const float dy = std::fabs(y - 32.0f);
    if (x >= 5.0f && x <= 13.0f && dy <= 6.0f)                       // the mouthpiece
        return !(x < 7.0f && dy > 4.0f) || (x - 7.0f) * (x - 7.0f) + (dy - 4.0f) * (dy - 4.0f) <= 4.0f;
    if (x > 13.0f && x <= 24.0f && dy <= 3.0f)                       // the neck
        return true;
    if (x > 24.0f && x <= 44.0f)                                      // the bell, flaring
    {
        const float t = (x - 24.0f) / 20.0f;
        return dy <= 3.0f + 13.0f * t * t;
    }
    if (x > 44.0f && x <= 47.0f && dy <= 17.0f)                      // its rim
        return true;
    if (x > 48.5f)                                                    // two sound waves
    {
        const float r = std::sqrt((x - 46.0f) * (x - 46.0f) + dy * dy);
        if (dy > (x - 46.0f) * 1.05f)
            return false;
        return (r >= 7.5f && r <= 10.0f) || (r >= 13.0f && r <= 15.5f);
    }
    return false;
}

static std::vector<uint8_t> hornTexels()
{
    const int Size = 64, Blocks = Size / 4;
    std::vector<uint8_t> out(size_t(Blocks * Blocks * 16), 0);
    for (int by = 0; by < Blocks; ++by)
        for (int bx = 0; bx < Blocks; ++bx)
        {
            uint8_t* b = &out[size_t((by * Blocks + bx) * 16)];
            for (int i = 0; i < 16; ++i)
            {
                const int px = bx * 4 + i % 4, py = by * 4 + i / 4;
                int in = 0;
                for (int s = 0; s < 16; ++s)
                    in += hornShape(float(px) + (float(s % 4) + 0.5f) / 4.0f, float(py) + (float(s / 4) + 0.5f) / 4.0f) ? 1 : 0;
                const int a = (in * 15 + 8) / 16;
                b[i / 2] |= uint8_t(a << ((i & 1) * 4));
            }
            b[8] = b[9] = b[10] = b[11] = 0xFF;   // both colours white, every texel the first
        }
    return out;
}

extern "C" uint32_t roam_host_horn_texture(void)
{
    static const char* const Name = "ROAM_HORN_ICON";
    static int s_state = 0;   // 1 loaded, -1 could not be
    if (!s_state)
    {
        s_state = -1;
        const std::vector<uint8_t> texels = hornTexels();
        const std::vector<uint8_t> pack = ug2::controlspack::buildPack(Name, texels.data(), texels.size(), 64, 64);
        win32::MemMap* map = nfsu2_guest_base ? new win32::MemMap(x86::reg32(pack.size())) : nullptr;
        const x86::reg32 at = map ? map->getBlockStart() : 0;
        if (at && s_app && s_cpu)
        {
            memcpy(nfsu2_guest_base + at, pack.data(), pack.size());
            const uint32_t args[2] = { at, uint32_t(pack.size()) };
            roam_win_call(0x00577AB0u, 0, 0, 2, args);
            s_state = 1;
            pf::logInfo("roam: horn button picture loaded (%u bytes)", unsigned(pack.size()));
        }
        else
            pf::logError("roam: horn button picture not loaded: no guest memory or no game call yet");
    }
    return s_state > 0 ? ug2::controlspack::nameHash(Name) : 0;
}

// the game's Master Volume (its Audio options: G_VOLUMES +0, a float 0 .. 1), which every horn follows
float horn_game_master(void)
{
    const uint32_t a = 0x0083aa28u;
    if (!nfsu2_guest_base || !roam_win_committed(a) || !roam_win_committed(a + 3u))
        return 1.0f;
    float v;
    memcpy(&v, nfsu2_guest_base + a, sizeof(v));
    return v >= 0.0f && v <= 1.0f ? v : 1.0f;
}

// a game file by its Windows path in the game's folder ("SOUND\\ENGINE\\X.GIN"); the Vita's card is not case sensitive
int roam_vita_game_path(const char* win, char* out, size_t outsz)
{
    const int n = snprintf(out, outsz, "%s/%s", GameFolder, win ? win : "");
    if (n <= 0 || size_t(n) >= outsz)
        return 0;
    for (char* c = out; *c; ++c)
        if (*c == '\\')
            *c = '/';
    return 1;
}

// src/lib/audio.cpp, on the output thread: the horns and friends' car sounds added to each block of the mix
// (interleaved stereo at 16-bit scale), as nfsu2-web's mixers add them (audio_web.c)
void roam_vita_audio_mix(int32_t* acc, unsigned frames, unsigned rate)
{
    if (!s_soundsLive || !acc || !frames || !rate)
        return;
    static float mix[2 * 1024];
    while (frames)
    {
        const unsigned n = frames < 1024 ? frames : 1024;
        memset(mix, 0, 2 * n * sizeof(mix[0]));
        horn_mix(mix, n, rate);
        carsfx_mix(mix, n, rate);
        for (unsigned i = 0; i < 2 * n; ++i)
            acc[i] += int32_t(mix[i] * 32767.0f);
        acc += 2 * n;
        frames -= n;
    }
}

// A game function with ecx, edx and n stack arguments, as frontend.cpp's callGuest: the CPU is restored afterwards.
uint32_t roam_win_call(uint32_t fn, uint32_t ecx, uint32_t edx, int n, const uint32_t* args)
{
    if (!s_app || !s_cpu)
        return 0;
    x86::CPU& cpu = *s_cpu;
    const x86::CPU saved = cpu;
    x86::reg32 esp = cpu.esp;
    for (int i = n - 1; i >= 0; --i)
        rc::st32(esp -= 4, args[i]);
    esp -= 4;   // the return address' place
    cpu.esp = esp;
    cpu.ecx = ecx;
    cpu.edx = edx;
    s_app->dynamic_call(fn, cpu);
    const uint32_t result = cpu.eax;
    cpu = saved;
    return result;
}

// A friend's car type's files opened ahead on the file worker (roam_game.c, ROAM_PREFETCH): the ones CarLoader opens
// for its load, so those opens find them kept open (win32::File::prewarm).
extern "C" void roam_win_prefetch_car(const char* type)
{
    if (!type || !*type || strlen(type) > 32 || strchr(type, '\\') || strchr(type, '/') || strstr(type, ".."))
        return;
    static const char* const files[] = { "GEOMETRY.BIN", "TEXTURES.BIN", "VINYLS.BIN", "PARTS_ANIMATIONS.BIN" };
    for (const char* name : files)
    {
        char path[96];
        snprintf(path, sizeof(path), "CARS\\%s\\%s", type, name);
        win32::File::prewarm(path);
    }
}

uint32_t roam_win_esp(void)
{
    return s_cpu ? s_cpu->esp : 0;
}

long roam_win_frame_no(void)
{
    return s_frame;
}

uint64_t roam_win_ns(void)
{
    return sceKernelGetProcessTimeWide() * 1000ull;
}

// A key for the trip (mp_vita.c autotest_tap): the pad's button the player would press, while the pad is held
// (Enter Cross, Escape Circle, Left the D-pad's); the synthesized keyboard's never reached the front end.
void roam_vita_tap(unsigned dik)
{
    switch (dik)
    {
    case 0x1C: win32::Gamepad::tapButton(win32::controls::bit(win32::controls::Cross)); break;
    case 0x01: win32::Gamepad::tapButton(win32::controls::bit(win32::controls::Circle)); break;
    case 0xCB: win32::Gamepad::tapButton(win32::controls::bit(win32::controls::DpadLeft)); break;
    default: roam_log("[mprace] no key 0x%02x on the Vita", dik); break;
    }
}

// Whether this game can host a lobby's race (roam_game.c mp_can_host): the game's LAN server, server.dll, translated
// into this build and the same file next to SPEED2.EXE (src/lib/guestmodule.cpp), with its server.cfg from the PC game:
// without it the server stops at "ServerConfig: config load failed" and never listens, so joiners are refused
const uint32_t ServerStateBytes = 0x011651E0 + 32;
static int s_hostRoom;              // 0 not set aside (yet, or again), 1 set aside, -1 no room   // (with room for a heap header of server.dll's CRT)

int roam_vita_can_host(void)
{
    if (!win32::guestmodule::available("server.dll"))
        return 0;
    static int cfg;                 // 0 not asked yet, 1 there, -1 not
    if (!cfg)
    {
        win32::File f("server.cfg", win32::GENERIC_READ, 0, win32::OPEN_EXISTING);
        cfg = static_cast<void*>(f) ? 1 : -1;
        pf::logInfo("server.cfg: %s", cfg > 0 ? "in the game folder" : "not in the game folder: no hosting of LAN "
                    "games (put the server.cfg of the PC game next to SPEED2.EXE)");
    }
    if (cfg < 0)
        return 0;
    // The server's state is one object of 0x11651E0 bytes (17 MB, server.dll 0x94CF4D: operator new at start). Later in
    // free roam, with friends' cars loaded and unloaded, guest memory rarely keeps a range that large (combined-test11:
    // "guest memory exhausted (requested 18239968 bytes)" when a lobby's server started). So it is set aside at the
    // first look, early, and lent to the server each time it starts; without room for it this game does not host.
    if (!s_hostRoom)
    {
        s_hostRoom = win32::heap::reserve(ServerStateBytes) ? 1 : -1;
        pf::logInfo("server.dll: %u KB %s for its server state", ServerStateBytes / 1024,
                    s_hostRoom > 0 ? "set aside" : "not available (guest memory too fragmented): this game does not host");
    }
    return s_hostRoom > 0;
}

// The notice when a lobby cannot be opened here (roam_game.c MP_NO_HOST): the files missing, or no room in guest memory
// for the server's state (it was not set aside early enough, see above)
const char* roam_vita_no_host_why(void)
{
    if (win32::guestmodule::available("server.dll") && s_hostRoom < 0)
        return "Hosting is unavailable until you restart the game (not enough free memory for the LAN server): join a "
               "lobby another player opens here";
    return "Hosting a race needs server.dll and server.cfg from the PC game (patch 1.2) next to SPEED2.EXE: join a lobby "
           "another player opens here";
}

// After a hosted race, in the main menu with the server gone (mprace.c): its memory back for the menus and the city's
// load (a 60000 KB stream pool that did not fit beside it, 2026-11-26), set aside again once free roam is back
// (heap.cpp: right after the city's stream pool, while there is still room; roam_vita_can_host from the trip's end
// finds it there).
void roam_vita_host_room_release(void)
{
    if (s_hostRoom > 0 && win32::heap::unreserve())
    {
        s_hostRoom = 0;
        pf::logInfo("server.dll: its %u KB given back until free roam is loaded again", ServerStateBytes / 1024);
    }
}

// the trip's cover over the game's menus (roam_game.c mp_cover)
static int s_coverMuted = 0;
void roam_vita_cover(const char* lines)
{
    ug2::tripcover::set(lines);
    // the LAN menus' sounds and music under it stay quiet: the way in to a race's lobby and the way back to free roam
    // (Jah, 2026-11-28); src/lib/audio.cpp fades the mix out and in again (roam_vita_audio_muted)
    __atomic_store_n(&s_coverMuted, lines && *lines ? 1 : 0, __ATOMIC_RELAXED);
}

// src/lib/audio.cpp, on the output thread: 1 while the trip's cover is up, the whole mix silent
int roam_vita_audio_muted(void)
{
    return __atomic_load_n(&s_coverMuted, __ATOMIC_RELAXED);
}

// roam_game.c build_ride_in: whether the game folder has a car type's folder (CARS/<name>/GEOMETRY.BIN and
// TEXTURES.BIN, what the car loader reads first), so another player's car of a type this install lacks (the European
// Corsa or Peugeot 106 on a US game folder) is shown as a stand-in instead of loading files that are not there.
// Asked once per type (the 46 of CarTypeInfo; the folder does not change while the game runs).
extern "C" int roam_car_files_here(uint32_t type, const char* name)
{
    static int8_t s_known[64];  // 0 not asked yet, 1 there, -1 missing
    if (!name || !*name || strlen(name) > 32 || strchr(name, '\\') || strchr(name, '/') || strstr(name, ".."))
        return 1;
    if (type < sizeof(s_known) && s_known[type])
        return s_known[type] > 0;
    int here = 1;
    for (const char* file : { "GEOMETRY.BIN", "TEXTURES.BIN" })
    {
        char win[64], path[512];
        struct stat st;
        snprintf(win, sizeof(win), "CARS\\%s\\%s", name, file);
        if (!roam_vita_game_path(win, path, sizeof(path)) || stat(path, &st) != 0 || !S_ISREG(st.st_mode))
            here = 0;
    }
    if (type < sizeof(s_known))
        s_known[type] = here ? 1 : -1;
    if (!here)
        pf::logInfo("roam: no CARS/%s folder here: other players' %s cars are shown as a stock car", name, name);
    return here;
}

// mod packs (runtime/modpacks.c): none on the Vita, every part is the game's own
uint32_t modpacks_for_others(uint32_t key)
{
    return key;
}

// the pose log (a test aid, PoseLog): not on the Vita
struct rh_file;
rh_file* rh_fopen(const char*) { return nullptr; }
int rh_fprintf(rh_file*, const char*, ...) { return 0; }
void rh_fflush(rh_file*) {}

}

namespace ug2 { namespace freeroam
{

void frame(win32::WinApplication* app, x86::CPU& cpu)
{
    static int s_state = 0;   // 0 not looked yet, 1 on, -1 off
    // nfsu2.xyz's mods that need no free roam with others: the .ini read once, then theirs every frame
    static bool s_modsIni = false;
    if (!s_modsIni)
    {
        s_modsIni = true;
        if (!s_haveIni)
            loadIni();
    }
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
    hiddenraces_frame();
    careerxyz::frame();
    garage::frame();
    {
        win32::WinApplication* const app0 = s_app;
        x86::CPU* const cpu0 = s_cpu;
        s_app = app;
        s_cpu = &cpu;
        plates_frame();
        travel_frame();
        s_app = app0;
        s_cpu = cpu0;
    }
    if (s_state < 0)
        return;
    if (!s_state)
    {
        // the clocks as they are now, in the game: a plugin (PSVshell, oclockvita, vita_cpu_tweaks) that raises the
        // CPU to 500 MHz does it after the start-up log's line, which shows the port's own 444
        pf::logInfo("roam: clocks now: arm %d MHz, bus %d MHz, gpu %d MHz", scePowerGetArmClockFrequency(),
                    scePowerGetBusClockFrequency(), scePowerGetGpuClockFrequency());
        loadIni();
        if (!s_haveIni || !optOn(roam_opt("NFSU2_ROAM")))
        {
            s_state = -1;
            if (s_haveIni)
                pf::logInfo("roam: %s says Enable = 0: free roam with others is off", IniPath);
            return;
        }
        if (!win32::revived::enabled())
        {
            s_state = -1;
            pf::logInfo("roam: free roam with others needs network=revived (the Revived server): off");
            return;
        }
        if (!nfsu2_guest_base)
            nfsu2_guest_base = win32::g_guestBase;
        revived_link_ensure();
        roam_vita_can_host();     // (sets the LAN server's memory aside now, before free roam fragments it)
        s_soundsLive = 1;   // horns and friends' car sounds from here on (roam_vita_audio_mix)
        // the names over the cars also need the game's own player-names option (0x8500C9, roam_game.c G_SHOW_NAMES)
        if (optOn(roam_opt("NFSU2_ROAM_LABELS")))
            rc::st8(0x008500C9, 1);
        s_state = 1;
        s_roamLive = true;
        roam_log("[roam] free roam with others (NFSU2FreeRoam, as the PC plugin), settings %s, through the Revived "
                 "server", IniPath);
        (void)GameFolder;
    }
    s_app = app;
    s_cpu = &cpu;
    ++s_frame;
    roam_game_frame(nullptr);
    showoff_frame(nullptr);   // (its guest calls go through roam_win_call on this frame's CPU too)
    s_gameThread = pf::Thread::currentId();
    drift_frame(nullptr);
    // the trip of a multiplayer race (out of free roam, the game's LAN race, back): its CPU is only passed along,
    // its guest calls go through roam_win_call on this frame's
    static CPU* const s_tripCpu = reinterpret_cast<CPU*>(s_tripRegs);
    mp_vita_port_frame();   // (a racer's quit, from the race's own port)
    mprace_frame(s_tripCpu);
    // the way out while the trip holds the buttons: Start + Select held 2 s (once: give the race up and drive back;
    // again: the controls back at once)
    {
        static uint64_t s_cancelSince;
        static bool s_cancelDone;
        const uint32_t both = win32::controls::bit(win32::controls::Start) | win32::controls::bit(win32::controls::Select);
        const bool held = mprace_owns_input() && (win32::Gamepad::rawInputs() & both) == both;
        const uint64_t now = pf::ticksUs();
        if (!held)
        {
            s_cancelSince = 0;
            s_cancelDone = false;
        }
        else if (!s_cancelSince)
            s_cancelSince = now;
        else if (!s_cancelDone && now - s_cancelSince >= 2000000)
        {
            s_cancelDone = true;
            roam_log("[mprace] f=%ld Start + Select held 2 s: the player calls the trip off", s_frame);
            mprace_player_cancel();
        }
    }
    const bool owns = mprace_owns_input() != 0;
    if (owns != s_padHeld)
    {
        s_padHeld = owns;
        win32::Gamepad::setPadHeld(owns);
        roam_log("[mprace] f=%ld the Vita's buttons %s", s_frame, owns ? "held: the trip drives the menus" : "back to the player");
    }
    s_app = nullptr;
    s_cpu = nullptr;
}

GuestScope::GuestScope(win32::WinApplication* app, x86::CPU& cpu)
    : m_app(s_app), m_cpu(s_cpu)
{
    if (!s_cpu)
    {
        s_app = app;
        s_cpu = &cpu;
    }
}

GuestScope::~GuestScope()
{
    s_app = m_app;
    s_cpu = m_cpu;
}

void hud(win32::WinApplication* app, x86::CPU& cpu)
{
    if (s_cpu)   // (inside free roam's own frame)
        return;
    // GPS distance (gpsdistance.c), free roam with others on or off: the HUD step's registers (esi its Player), its
    // scratch 256 bytes below the stack and its guest calls 1 KB below that, so they never run over it
    if (!nfsu2_guest_base)
        nfsu2_guest_base = win32::g_guestBase;
    if (optOn(roam_opt("NFSU2_GPS_DISTANCE")))
    {
        ::CPU regs = {};
        regs.esi = cpu.esi;
        regs.esp = cpu.esp;
        regs.edx = cpu.edx;
        const x86::reg32 esp = cpu.esp;
        cpu.esp = (esp - 0x500) & ~15u;
        s_app = app;
        s_cpu = &cpu;
        gpsdistance_hud(&regs);
        s_app = nullptr;
        s_cpu = nullptr;
        cpu.esp = esp;
    }
    if (!s_roamLive)   // (free roam with others not started)
        return;
    static int s_labels = -1;
    if (s_labels < 0)
        s_labels = optOn(roam_opt("NFSU2_ROAM_LABELS")) ? 1 : 0;
    if (s_labels)
        rc::st8(0x008500C9, 1);   // the game's player-names option, which the names follow (G_SHOW_NAMES)
    s_app = app;
    s_cpu = &cpu;
    roam_game_hud(nullptr);
    s_app = nullptr;
    s_cpu = nullptr;
}

}}
