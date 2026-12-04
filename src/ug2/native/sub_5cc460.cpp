// Motion blur (sub_5cc460) at half size, optimised_motion_blur: two buffers of its own replace the shared ones,
// which rain and depth of field also read.

#include <native/common.h>
#include <platform/config.h>
#include <platform/log.h>
#include <winapi/d3d9_native.h>

namespace ug2
{

void sub_5cc460_guest(win32::WinApplication* app, x86::CPU& cpu);

namespace native
{

namespace
{

using x86::reg32;

const reg32 DevicePointer = 0x870974, ScreenWidth = 0x870980, ScreenHeight = 0x870984, FsaaLevel = 0x870D08;
const reg32 TargetFormat = 0x7FF778, Textures = 0x86EB88, Surfaces = 0x86EB0C;
const reg32 CreateTexture = 0x5C, GetSurfaceLevel = 0x48;

struct Buffers
{
    reg32 device = 0, texture[2] = {}, surface[2] = {};
    bool failed = false;
};
Buffers s_buffers;

// Calls a COM method of the guest object; HRESULT.
reg32 call(win32::WinApplication* app, x86::CPU& cpu, reg32 object, reg32 method, std::initializer_list<reg32> arguments)
{
    reg32 esp = cpu.esp;
    for (const reg32* a = arguments.end(); a != arguments.begin();)
        rc::st32(esp -= 4, *--a);
    rc::st32(esp -= 4, object);
    cpu.esp = esp - 4;
    cpu.ip = rc::ld32(rc::ld32(object) + method);
    app->dynamic_call(cpu.ip, cpu);
    return cpu.eax;
}

// The half-size targets of this device; created once.
bool ready(win32::WinApplication* app, x86::CPU& cpu)
{
    Buffers& b = s_buffers;
    const reg32 device = rc::ld32(DevicePointer);
    if (b.device == device)
        return !b.failed;
    b = Buffers();
    b.device = device;
    const reg32 width = rc::ld32(ScreenWidth) / 2, height = rc::ld32(ScreenHeight) / 2, format = rc::ld32(TargetFormat);
    const x86::CPU saved = cpu;
    cpu.esp -= 64;
    const reg32 out = cpu.esp + 32;
    for (int i = 0; i < 2 && !b.failed; ++i)
    {
        rc::st32(out, 0);
        b.failed = call(app, cpu, device, CreateTexture, { width, height, 1, 1, format, 0, out, 0 }) != 0;
        b.texture[i] = rc::ld32(out);
        cpu.esp = saved.esp - 64;
        if (b.failed)
            break;
        rc::st32(out, 0);
        b.failed = call(app, cpu, b.texture[i], GetSurfaceLevel, { 0, out }) != 0;
        b.surface[i] = rc::ld32(out);
        cpu.esp = saved.esp - 64;
    }
    const bool terminate = cpu.terminate;
    cpu = saved;
    cpu.terminate = terminate;
    pf::logInfo("blur: optimised_motion_blur: two %ux%u buffers%s", unsigned(width), unsigned(height),
                b.failed ? " could not be made, full size kept" : "");
    return !b.failed && !terminate;
}

}

void sub_5cc460(win32::WinApplication* app, x86::CPU& cpu)
{
    static const bool on = pf::Config::getBool("optimised_motion_blur", true);
    // With FSAA the back buffer is lent to the shared buffers, which need its size.
    if (!on || rc::ld32(FsaaLevel) || !ready(app, cpu))
    {
        sub_5cc460_guest(app, cpu);
        return;
    }
    reg32 texture[2], surface[2];
    for (reg32 i = 0; i < 2; ++i)
    {
        texture[i] = rc::ld32(Textures + 4 * i);
        surface[i] = rc::ld32(Surfaces + 4 * i);
        rc::st32(Textures + 4 * i, s_buffers.texture[i]);
        rc::st32(Surfaces + 4 * i, s_buffers.surface[i]);
    }
    win32::d3d9::bridge::g_shrinkCopies = true;
    sub_5cc460_guest(app, cpu);
    win32::d3d9::bridge::g_shrinkCopies = false;
    for (reg32 i = 0; i < 2; ++i)
    {
        rc::st32(Textures + 4 * i, texture[i]);
        rc::st32(Surfaces + 4 * i, surface[i]);
    }
}

}}
