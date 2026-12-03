// pad_record: writes what the player presses in a form boot_steps and pad_script replay. DEV_TOOLS only.

#include "padrecord.h"

#ifdef DEV_TOOLS
#include "game_folder.h"

#include <lib/controls.h>
#include <lib/gamepad.h>
#include <platform/config.h>
#include <platform/log.h>
#include <platform/switches.h>

#include <cstdio>
#endif

namespace ug2 { namespace padrecord {

#ifdef DEV_TOOLS

namespace {

const char* const InputNames[win32::controls::InputCount] = {
    "cross", "circle", "square", "triangle", "l", "r", "select", "start",
    "up", "down", "left", "right", "l2", "r2", "l3", "r3",
};
const uint32_t MenuInputs = 0xFFF;      // boot_steps names only the buttons and the d-pad

bool s_on = false;
FILE* s_steps = nullptr;
FILE* s_pad = nullptr;
unsigned s_tokens = 0;
std::string s_screen;                   // the screen the next token waits for, empty once a token used it
uint32_t s_screenFrame = 0;             // first frame of s_screen
uint32_t s_lastEnd = 0;                 // frame the last press ended
uint32_t s_pressStart = 0;
uint32_t s_pressInputs = 0;             // buttons held so far in the current press, 0 for none
std::string s_seen;                     // the screen shown now
std::string s_pressScreen;              // the screen shown when the current press began
bool s_driving = false;
uint64_t s_driveStep = 0;
std::string s_lastLine;                 // the last pad line written, without its step

std::string folder()
{
#if defined(__vita__)
    return gameFolder() + "/";
#else
    return std::string();
#endif
}

std::string names(uint32_t inputs)
{
    std::string text;
    for (int i = 0; i < win32::controls::InputCount; ++i)
    {
        if (inputs & (1u << i))
            text += (text.empty() ? "" : "+") + std::string(InputNames[i]);
    }
    return text.empty() ? "-" : text;
}

void endPress(uint32_t frame)
{
    char token[160];
    const bool anchored = !s_screen.empty();
    const uint32_t from = anchored ? s_screenFrame : s_lastEnd + 1;
    const unsigned delay = s_pressStart > from ? s_pressStart - from : 0;
    const unsigned hold = frame > s_pressStart ? frame - s_pressStart : 1;
    snprintf(token, sizeof(token), "%s%s%s%s/%u:%u", s_tokens ? "," : "", names(s_pressInputs).c_str(),
             anchored ? "@" : "", anchored ? s_screen.c_str() : "", delay, hold);
    fputs(token, s_steps);
    fflush(s_steps);
    ++s_tokens;
    s_screen.clear();
    s_lastEnd = frame;
    s_pressInputs = 0;
    if (s_seen != s_pressScreen)
    {
        s_screen = s_seen;
        s_screenFrame = frame + 1;
    }
}

}

void configure()
{
    s_on = NFSU_DEV_BOOL("pad_record", false);
    if (!s_on)
        return;
    const std::string steps = folder() + "record_steps.txt", pad = folder() + "record_pad.txt";
    s_steps = fopen(steps.c_str(), "w");
    s_pad = fopen(pad.c_str(), "w");
    if (!s_steps || !s_pad)
    {
        pf::logError("pad_record: cannot write %s or %s", steps.c_str(), pad.c_str());
        s_on = false;
        return;
    }
    fputs("# pad_record: the drive from its first frame, for pad_script\n", s_pad);
    fflush(s_pad);
    pf::logInfo("pad_record: menu presses to %s (boot_steps=file:%s), the drive to %s (pad_script)", steps.c_str(),
                steps.c_str(), pad.c_str());
}

void menuFrame(uint32_t frame, const std::string& bootScreen, const std::string& screen)
{
    if (!s_on || s_driving)
        return;
    const std::string& name = screen != "-" ? screen : bootScreen;
    if (name != s_seen && name != "-")
    {
        s_seen = name;
        if (!s_pressInputs)
        {
            s_screen = name;
            s_screenFrame = frame;
        }
    }
    uint32_t inputs;
    float sticks[4];
    win32::Gamepad::getPad(&inputs, sticks);
    inputs &= MenuInputs;
    if (inputs && !s_pressInputs)
    {
        s_pressStart = frame;
        s_pressScreen = s_seen;
        if (!s_tokens && s_screen.empty())
        {
            s_screen = s_seen;
            s_screenFrame = frame;
        }
    }
    if (inputs)
        s_pressInputs |= inputs;
    else if (s_pressInputs)
        endPress(frame);
}

void driveFrame(bool driving)
{
    if (!s_on || (!s_driving && !driving))
        return;
    if (!s_driving)
    {
        s_driving = true;
        pf::logInfo("pad_record: the drive starts; menu recording ends after %u steps", s_tokens);
    }
    uint32_t inputs;
    float sticks[4];
    win32::Gamepad::getPad(&inputs, sticks);
    char line[160];
    snprintf(line, sizeof(line), " %s %.5f %.5f %.5f %.5f\n", names(inputs).c_str(), sticks[0], sticks[1], sticks[2],
             sticks[3]);
    if (s_lastLine != line)
    {
        fprintf(s_pad, "%llu%s", (unsigned long long)s_driveStep, line);
        fflush(s_pad);
        s_lastLine = line;
    }
    ++s_driveStep;
}

#else

void configure() {}
void menuFrame(uint32_t, const std::string&, const std::string&) {}
void driveFrame(bool) {}

#endif

}}
