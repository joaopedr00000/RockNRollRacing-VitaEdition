cmake_minimum_required(VERSION 3.20)
project(RockNRollRacingVita C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(ROOT "${CMAKE_CURRENT_LIST_DIR}/../..")
set(SNESRECOMP_ROOT "${ROOT}/snesrecomp")
option(RNRR_VITA_AOT "Link privately generated AOT code" OFF)
option(RNRR_VITA_LTO "Experimental link-time optimization" OFF)
set(SNESRECOMP_ENABLE_MODS OFF CACHE BOOL "" FORCE)
set(SNESRECOMP_SDL_BACKEND SDL2 CACHE STRING "" FORCE)
if(NOT EXISTS "${SNESRECOMP_ROOT}/runner/runner.cmake")
  message(FATAL_ERROR "Initialize the pinned framework submodules and apply tools/apply_patches.sh")
endif()
include("${SNESRECOMP_ROOT}/runner/runner.cmake")
# The Vita has no shell-based desktop ROM picker.
list(FILTER SNESRECOMP_RUNNER_SOURCES EXCLUDE REGEX "/launcher(_picker|_cache)?\\.c$")
# No desktop host, launcher, OpenGL, or on-device code generation.
add_executable(rnrr_vita
  ${SNESRECOMP_RUNNER_SOURCES}
  main.c platform_compat.c scale2x.c ../input.c
  ${ROOT}/src/host_contract.c ${ROOT}/src/game_rtl.c
  ${ROOT}/src/rnrr_display.c ${ROOT}/src/rnrr_msu.c
  ${ROOT}/src/rnrr_rompatch.c ${ROOT}/src/gen_stubs.c
  ${SNESRECOMP_ROOT}/runner/src/desktop/host_clock.c)
target_include_directories(rnrr_vita PRIVATE
  ${ROOT}/src ${ROOT}/recomp ${CMAKE_CURRENT_LIST_DIR}/..
  ${SNESRECOMP_RUNNER_INCLUDE_DIRS}
  ${SNESRECOMP_ROOT}/runner/src/desktop)
target_link_libraries(rnrr_vita PRIVATE ${SNESRECOMP_RUNNER_LIBRARIES}
  SceCtrl_stub SceIofilemgr_stub SceProcessmgr_stub)
target_compile_definitions(rnrr_vita PRIVATE RNRR_VITA_AOT=$<BOOL:${RNRR_VITA_AOT}>)
snesrecomp_target_sdl(rnrr_vita)
# Keep the SDK ABI, specialize scheduling and SIMD for Cortex-A9.
target_compile_options(rnrr_vita PRIVATE -O3 -mcpu=cortex-a9 -mfpu=neon -ffunction-sections -fdata-sections)
if(RNRR_VITA_LTO)
  target_compile_options(rnrr_vita PRIVATE -flto=auto)
  target_link_options(rnrr_vita PRIVATE -flto=auto)
endif()
# SDL2 on Vita can link VitaGL, which contains C++ code.
set_target_properties(rnrr_vita PROPERTIES LINKER_LANGUAGE CXX)
target_link_libraries(rnrr_vita PRIVATE -Wl,--whole-archive pthread -Wl,--no-whole-archive)
target_link_options(rnrr_vita PRIVATE -Wl,--wrap=readlink)
if(RNRR_VITA_AOT)
  snesrecomp_target_generated_code(rnrr_vita "${ROOT}/src/gen")
else()
  target_sources(rnrr_vita PRIVATE interpreter_dispatch.c)
endif()
include("$ENV{VITASDK}/share/vita.cmake" REQUIRED)
vita_create_self(eboot.bin rnrr_vita)
vita_create_vpk(RockNRollRacingVita.vpk RNRRV0001 eboot.bin VERSION "00.04" NAME "Rock N Roll Racing Vita Experimental")
