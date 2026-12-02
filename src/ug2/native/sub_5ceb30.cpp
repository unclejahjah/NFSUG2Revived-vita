// Forwards to the translated SubmitMesh (0x5ceb30) and tags the entry it queued with the current offload category.

#include <native/common.h>
#include <offload.h>
#ifdef DEV_TOOLS
#include "../../dev/draw_objects.h"
#endif

namespace ug2
{

void sub_5ceb30_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

void sub_5ceb30(win32::WinApplication* app, x86::CPU& cpu)
{
#ifdef DEV_TOOLS
    const bool objects = drawobj::on();
#else
    const bool objects = false;
#endif
    const x86::reg32 info = offload::counting() || objects ? argument(cpu, 4) : 0;
    sub_5ceb30_guest(app, cpu);
    if (info && offload::counting())
        offload::submitted(info);
#ifdef DEV_TOOLS
    if (info && objects)
        drawobj::submitted(info);
#endif
}

}}
