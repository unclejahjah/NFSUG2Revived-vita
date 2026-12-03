#ifndef UG2_NATIVE_UNLIMITER_GUEST_H_
#define UG2_NATIVE_UNLIMITER_GUEST_H_

// Guest calls and file reads shared by NFSU2 Unlimiter's Extra Customization natives.

#include "../unlimiter.h"
#include <native/common.h>
#include <initializer_list>
#include <string>

namespace ug2 { namespace native { namespace unl {

typedef x86::reg32 reg32;
typedef void (*Guest)(win32::WinApplication*, x86::CPU&);

// Guest call with ecx and stack words; false on terminate.
inline bool call(win32::WinApplication* app, x86::CPU& cpu, Guest callee, std::initializer_list<reg32> words,
                 reg32 self = 0)
{
    const reg32 saved = cpu.esp;
    for (const reg32* w = words.end(); w != words.begin();)
    {
        cpu.esp -= 4;
        rc::st32(cpu.esp, *--w);
    }
    cpu.ecx = self;
    cpu.esp -= 4;
    callee(app, cpu);
    cpu.esp = saved;
    return !cpu.terminate;
}

// The same through a guest address, for virtual methods.
inline bool callAt(win32::WinApplication* app, x86::CPU& cpu, reg32 address, std::initializer_list<reg32> words,
                   reg32 self)
{
    const reg32 saved = cpu.esp;
    for (const reg32* w = words.end(); w != words.begin();)
    {
        cpu.esp -= 4;
        rc::st32(cpu.esp, *--w);
    }
    cpu.ecx = self;
    ::native::callGuest(app, cpu, address);
    cpu.esp = saved;
    return !cpu.terminate;
}

// Virtual method at byte offset slot of self's table.
inline bool callVirtual(win32::WinApplication* app, x86::CPU& cpu, reg32 self, reg32 slot,
                        std::initializer_list<reg32> words)
{
    return callAt(app, cpu, rc::ld32(rc::ld32(self) + slot), words, self);
}

// bStringHash 0x43DB50 and bStringHash2 0x43DB80.
inline reg32 hash(const std::string& text, reg32 start = 0xffffffff)
{
    reg32 h = start;
    for (unsigned char c : text)
        h = h * 33 + c;
    return h;
}

inline std::string guestString(reg32 address)
{
    std::string text;
    for (; text.size() < 256; ++address)
    {
        const char c = char(rc::ld8(address));
        if (!c)
            break;
        text += c;
    }
    return text;
}

// A float result from st0, popped.
inline float popFloat(x86::CPU& cpu)
{
    return float(cpu.fpu.pop());
}

const reg32 FECarConfigRef = 0x8389ac, CarCustomizeManager = 0x8392c0, CarCustomizeManager0 = 0x838980;
const reg32 CarPartDB = 0x8a2b68, FEDatabase = 0x850078, ThePlayerCareer = 0x85ad40;
const reg32 IceSideBarOverlayName = 0x7fa204;

// The tuned car's type: FECarConfig's method at +4.
inline bool tuningCarType(win32::WinApplication* app, x86::CPU& cpu, int* type)
{
    const reg32 config = rc::ld32(FECarConfigRef);
    if (!callVirtual(app, cpu, config, 4, {}))
        return false;
    *type = int32_t(cpu.eax);
    return true;
}

// UnlimiterData\<car>.ini over UnlimiterData\_General.ini, as CarINI.ReadInteger(s, k, GeneralINI.ReadInteger(s, k, d)).
class CarFiles
{
public:
    explicit CarFiles(int carType)
        : m_car(unlimiter::CarDataFolder + unlimiter::carTypeName(carType) + ".ini"), m_general(unlimiter::GeneralFile)
    {
    }
    int read(const char* section, const char* key, int fallback) const
    {
        return m_car.readInteger(section, key, m_general.readInteger(section, key, fallback));
    }
    bool on(const char* section, const char* key, int fallback) const { return read(section, key, fallback) != 0; }

private:
    unlimiter::ModIni m_car, m_general;
};

}}}

#endif
