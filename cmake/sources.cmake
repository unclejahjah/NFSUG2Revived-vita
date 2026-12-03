# Hand-written runtime sources. The generated game code is globbed separately.

# Direct3D frame model and texture layouts (platform neutral).
set(NFSU_RENDER_SOURCES
  src/platform/render.cpp
  src/platform/render_plan.cpp
  src/platform/smoke.cpp
  src/platform/trails.cpp
  src/platform/texture.cpp
)
# Direct3D 9 and D3DX layer.
set(NFSU_D3D9_SOURCES
  src/lib/winapi/d3d9.cpp
  src/lib/winapi/d3d9_device.cpp
  src/lib/winapi/d3d9_native.cpp
  src/lib/winapi/d3d9_record.cpp
  src/lib/winapi/d3d9_resources.cpp
  src/lib/winapi/d3d9_state.cpp
  src/lib/winapi/d3dx9.cpp
)

set(NFSU_PLATFORM_SOURCES
  ${NFSU_RENDER_SOURCES}
  src/platform/cfgfile.cpp
  src/platform/config.cpp
  src/platform/crashlog.cpp
  src/platform/kubridge_stub.cpp
  src/platform/cores.cpp
  src/platform/filesystem.cpp
  src/platform/jobs.cpp
  src/platform/ime.cpp
  src/platform/log.cpp
  src/platform/memfuncs.cpp
  src/platform/mp3dec.cpp
  src/platform/mp4.cpp
  src/platform/limiter.cpp
  src/platform/perf.cpp
  src/platform/sampler.cpp
  src/platform/settings.cpp
  src/platform/stall.cpp
  src/platform/time.cpp
  src/platform/video.cpp
  src/platform/sha256.cpp
  src/platform/sync.cpp
  src/platform/textfile.cpp
  src/platform/msgqueue.cpp
  src/platform/mmx_selftest.cpp
  src/platform/fpu_selftest.cpp
  src/platform/gxm/gxm_device.cpp
  src/platform/gxm/gxm_render.cpp
)

set(NFSU_LIB_SOURCES
  src/lib/audio.cpp
  src/lib/controls.cpp
  src/lib/cpu.cpp
  src/lib/event.cpp
  src/lib/file.cpp
  src/lib/fpucontrol.cpp
  src/lib/gamepad.cpp
  src/lib/gamethreads.cpp
  src/lib/guestmodule.cpp
  src/lib/heap.cpp
  src/lib/jump.cpp
  src/lib/library.cpp
  src/lib/memlog.cpp
  src/lib/mutex.cpp
  src/lib/palette.cpp
  src/lib/registry.cpp
  src/lib/renderer.cpp
  src/lib/surface.cpp
  src/lib/thread.cpp
  src/lib/timer.cpp
  src/lib/winapp.cpp
  src/lib/window.cpp
)

set(NFSU_WINAPI_SOURCES
  ${NFSU_D3D9_SOURCES}
  src/lib/winapi/advapi32.cpp
  src/lib/winapi/com.cpp
  src/lib/winapi/ddraw.cpp
  src/lib/winapi/dinput.cpp
  src/lib/winapi/dinput8.cpp
  src/lib/winapi/dsound.cpp
  src/lib/winapi/gdi32.cpp
  src/lib/winapi/iforce2.cpp
  src/lib/winapi/imports.cpp
  src/lib/winapi/kernel32.cpp
  src/lib/winapi/netapi32.cpp
  src/lib/winapi/ole32.cpp
  src/lib/winapi/shell32.cpp
  src/lib/winapi/shfolder.cpp
  src/lib/winapi/support.cpp
  src/lib/winapi/tapi32.cpp
  src/lib/winapi/user32.cpp
  src/lib/winapi/waitprobe.cpp
  src/lib/winapi/winmm.cpp
  src/lib/winapi/ws2_32.cpp
  src/lib/winapi/ddraw/idirectdraw2.cpp
  src/lib/winapi/ddraw/idirectdrawpalette.cpp
  src/lib/winapi/ddraw/idirectdrawsurface.cpp
  src/lib/winapi/dinput/idirectinput2.cpp
  src/lib/winapi/dinput/idirectinput8.cpp
  src/lib/winapi/dinput/idirectinputdevice.cpp
  src/lib/winapi/dsound/idirectsound.cpp
  src/lib/winapi/dsound/idirectsound3dlistener.cpp
  src/lib/winapi/dsound/idirectsoundbuffer.cpp
)

# Port code that works with guest addresses of SPEED2.EXE (main.cpp is added by the executable).
file(GLOB NFSU_GAME_PORT_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}
     ${CMAKE_SOURCE_DIR}/src/ug2/*.cpp ${CMAKE_SOURCE_DIR}/src/ug2/native/*.cpp)
list(REMOVE_ITEM NFSU_GAME_PORT_SOURCES src/ug2/main.cpp)
# PC mods (src/mods, a folder each): setting.cpp and <mod>_settings.cpp are the game's too, the rest the launcher's;
# <mod>_install.cpp and the folders below a mod's come with the mod downloads.
file(GLOB NFSU_MOD_SETTING_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}
     ${CMAKE_SOURCE_DIR}/src/mods/setting.cpp ${CMAKE_SOURCE_DIR}/src/mods/*/*_settings.cpp)
list(APPEND NFSU_GAME_PORT_SOURCES ${NFSU_MOD_SETTING_SOURCES})
file(GLOB NFSU_MOD_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}
     ${CMAKE_SOURCE_DIR}/src/mods/*.cpp ${CMAKE_SOURCE_DIR}/src/mods/*/*.cpp)
file(GLOB NFSU_MOD_INSTALL_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR}
     ${CMAKE_SOURCE_DIR}/src/mods/*/*_install.cpp ${CMAKE_SOURCE_DIR}/src/mods/*/*/*.cpp)
list(REMOVE_ITEM NFSU_MOD_SOURCES ${NFSU_MOD_INSTALL_SOURCES})
if(NOT DEV_SETTINGS)
  # Bayview's Best is in developer builds only.
  list(FILTER NFSU_MOD_SOURCES EXCLUDE REGEX "^src/mods/bayview/")
  list(FILTER NFSU_MOD_INSTALL_SOURCES EXCLUDE REGEX "^src/mods/bayview/")
endif()
if(DEV_TOOLS)
  file(GLOB NFSU_DEV_SOURCES CONFIGURE_DEPENDS RELATIVE ${CMAKE_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/src/dev/*.cpp)
  list(APPEND NFSU_GAME_PORT_SOURCES ${NFSU_DEV_SOURCES})
endif()

# Runtime sources that include headers generated from the game binary (ug2_layout.h).
set(NFSU_GENERATED_HEADER_SOURCES
  src/lib/memmap.cpp
)

# Runtime sources that build without the generated code (the CI runtime check).
set(NFSU_STANDALONE_SOURCES
  ${NFSU_PLATFORM_SOURCES}
  ${NFSU_LIB_SOURCES}
  ${NFSU_WINAPI_SOURCES}
  ${NFSU_GAME_PORT_SOURCES}
)

set(NFSU_RUNTIME_SOURCES
  ${NFSU_STANDALONE_SOURCES}
  ${NFSU_GENERATED_HEADER_SOURCES}
)
