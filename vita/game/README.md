# B002 — actual game host, experimental
This is not the color-bar diagnostic. It connects the original title-specific
runtime, race logic, PPU renderer and audio to a dedicated Vita host. Public
compatibility builds execute user ROM code through the framework interpreter.
AOT builds require the user's locally generated C and are not distributed.
Neither build embeds any ROM, recorded music or generated game code in public
artifacts. The upstream noncommercial license applies.

Install the VPK and copy a legally obtained USA ROM to
`ux0:data/RockNRollRacing/game.sfc`. Both headered and headerless forms are
accepted when their 1 MiB payload matches the verified SHA-256.
Logs: `ux0:data/RockNRollRacing/port.log`.
Controls: physical SNES equivalents, left stick or D-pad, Select+L quick save,
Select+R quick load, Select+Start exit. Optional MSU-1: put a compatible
user-owned pack (.ips/.bps and .pcm) in music/ and create music/enabled.
MSU-1 behavior is untested. Do not distribute commercial recordings.

Build:
```sh
git submodule update --init --recursive
bash tools/apply_patches.sh
cmake -S vita/game -B build-vita-game -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake" -DCMAKE_BUILD_TYPE=Release
cmake --build build-vita-game --parallel
```
Private AOT: run tools/regen-vita.sh /path/to/your/game.sfc on Linux with the
framework's code generation prerequisites, then configure a separate build
with -DRNRR_VITA_AOT=ON. Generated files must remain local.
The current host targets 960x544, widescreen, upstream 30 Hz race patch and
60 Hz display pacing. These are implementation targets, not validated
performance. No enhanced 3D physics or meshes yet; no public release tag.

## B004 performance profiles
Default: FAST_4_3_GPU (original raster and GPU scaling, no frame history or CPU Scale2x). SELECT+TRIANGLE cycles WIDE_GPU, WIDE_SCALE2X and B003_INTERPOLATION, then returns to FAST. The original 30 Hz guest patch is retained in all profiles. Test the same race in each mode. No frame skipping or mandatory overclock. `port.log` reports actual guest, raster, filter, upload and present times in ms every 2 seconds. Guest time includes CPU and synchronized APU work. Present includes GPU and VSync waits. The default fast path still needs hardware validation, especially split-screen OAM changes. Optional -DRNRR_VITA_LTO=ON is an unvalidated experiment.
