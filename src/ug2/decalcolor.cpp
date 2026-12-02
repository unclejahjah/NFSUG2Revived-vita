// UI_DecalMain forwards Square to the open overlay, which also gets it from the pad: two toggles. The forwarded one is dropped.

#include "decalcolor.h"
#include "psbarlogic.h"

#include <recomp.h>

namespace ug2 { namespace decalcolor {

namespace
{

using x86::reg32;

const reg32 DecalMainMessage = 0x0056B3B0;  // thiscall (message, object, param 1, param 2), ret 16
const reg32 OverlayOpen = 0x174;            // byte of the screen object

win32::MethodPtr s_message = nullptr;

void messageHook(win32::WinApplication* app, x86::CPU& cpu)
{
    if (rc::ld32(cpu.esp + 4) == psbar::MsgButton1 && rc::ld8(cpu.ecx + OverlayOpen))
    {
        cpu.esp += 20;
        return;
    }
    s_message(app, cpu);
}

}

void install(win32::WinApplication& app)
{
    s_message = app.replaceMethod(DecalMainMessage, messageHook);
}

}}
