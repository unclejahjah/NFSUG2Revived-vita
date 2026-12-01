// nitro_accelerates: see nitrogas.h.

#include "nitrogas.h"

#include <lib/winapp.h>
#include <platform/config.h>
#include <platform/log.h>
#include <recomp.h>

namespace ug2 { namespace nitrogas {

namespace
{

using x86::reg32;

// Event handlers: cdecl (port, event, value, listener data).
const reg32 ThrottleHandler = 0x00416DE0, NitroHandler = 0x00605C50;
const reg32 ThrottleEvent = 0x91, NitroEvent = 0xA3;    // JOY_EVENT_THROTTLE, JOY_EVENT_NITRO_BOOST
const reg32 JoyHandlers = 0x008655A0, JoyPortSize = 0x1C8, JoyPortCount = 2;

win32::MethodPtr s_throttle = nullptr, s_nitro = nullptr;
Throttle s_ports[JoyPortCount];

// The port's listener for an event, 0 for none.
reg32 listener(reg32 port, reg32 event)
{
    const reg32 list = JoyHandlers + port * JoyPortSize;
    for (reg32 node = rc::ld32(list); node && node != list; node = rc::ld32(node))
    {
        if (rc::ld32(node + 8) == event)
            return node;
    }
    return 0;
}

void sendThrottle(win32::WinApplication* app, x86::CPU& cpu, reg32 port)
{
    const reg32 node = listener(port, ThrottleEvent);
    if (!node || rc::ld32(node + 0x10) != ThrottleHandler)
        return;
    const x86::CPU saved = cpu;
    cpu.esp -= 20;
    rc::st32(cpu.esp + 4, port);
    rc::st32(cpu.esp + 8, ThrottleEvent);
    rc::st32(cpu.esp + 12, s_ports[port].value());
    rc::st32(cpu.esp + 16, rc::ld32(node + 0x14));
    s_throttle(app, cpu);
    cpu = saved;
}

void throttleHook(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 port = rc::ld32(cpu.esp + 4);
    if (port < JoyPortCount && rc::ld32(cpu.esp + 8) == ThrottleEvent)
    {
        s_ports[port].player = rc::ld8(cpu.esp + 12);
        rc::st32(cpu.esp + 12, s_ports[port].value());
    }
    s_throttle(app, cpu);
}

void nitroHook(win32::WinApplication* app, x86::CPU& cpu)
{
    const reg32 port = rc::ld32(cpu.esp + 4), event = rc::ld32(cpu.esp + 8);
    const bool held = rc::ld8(cpu.esp + 12) != 0;
    s_nitro(app, cpu);
    if (cpu.terminate || port >= JoyPortCount || event != NitroEvent || s_ports[port].nitro == held)
        return;
    s_ports[port].nitro = held;
    sendThrottle(app, cpu, port);
}

}

void install(win32::WinApplication& app)
{
    if (!pf::Config::getBool("nitro_accelerates", false))
        return;
    s_throttle = app.replaceMethod(ThrottleHandler, throttleHook);
    s_nitro = app.replaceMethod(NitroHandler, nitroHook);
    pf::logInfo("nitrogas: the nitro event also sends full throttle");
}

void frame(win32::WinApplication* app, x86::CPU& cpu)
{
    for (reg32 port = 0; port < JoyPortCount; ++port)
    {
        if (!s_ports[port].nitro || listener(port, NitroEvent))
            continue;
        s_ports[port].nitro = false;
        sendThrottle(app, cpu, port);
    }
}

}}
