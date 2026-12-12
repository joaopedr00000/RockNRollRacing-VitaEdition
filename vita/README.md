# Vita Edition — native bring-up (experimental)
This directory is a separate hardware/host diagnostic, not the playable game. The original PC build is unchanged. Do not distribute this as a game release.

## Build the diagnostic
With VitaSDK installed:
```sh
cmake -S vita -B build-vita-lab -DCMAKE_BUILD_TYPE=Release -DCMAKE_TOOLCHAIN_FILE="$VITASDK/share/vita.toolchain.cmake"
cmake --build build-vita-lab
```
Install RnrrVitaLab.vpk on hardware or Vita3K. It displays a 960x544 test pattern, changes the color when controls are pressed, and exits with START+SELECT. It contains no game assets. It does not test the original game's performance.

## Native port gates
1. Confirm the exact pinned snesrecomp runner builds for ARMv7. Separate its desktop host, OpenGL, launcher, subprocess/codegen, and filesystem assumptions. Generate code on a PC using the player's own verified ROM; never commit generated C or ROMs. A setup-only package must not claim to be playable.
2. Integrate runner frame, controller, audio and save APIs with a native Vita host. Use ux0:data/RockNRollRacing/ for writable user data. Retain original timing, race/garage/campaign logic and 4:3 menus; widescreen races at 960x544. Validate input, audio, suspend/resume, save and reset.
3. Benchmark stock game, 30 Hz race update and 60 Hz presentation independently; no forced hardware overclock. MSU-1 currently switches to interpreter, so compare frame pacing and audio underruns with/without it before selecting an audio path.
4. Enhanced renderer: extract scene state from the runner, keep classic presentation as fallback. Implement VitaGL meshes/materials, low-cost shadows, particles and weather. Keep race camera and collision topology. Do not infer gameplay geometry from rendered pixels.
5. Enhanced physics: optional mode, fixed timestep, collision and traction tuning, jumps, weapons, AI and race completion regression. Preserve the original campaign and upgrade economy; separate saves if rules change.
6. User-owned audio: existing MSU-1 pack remains the first compatibility path; future streaming MP3/OGG mixer must not distribute copyrighted recordings. Test music and announcer/SFX balance.
7. Profile on real hardware before enabling dynamic CPU workers, optional CapUnlocker, PVRTC and LTO/PGO. Do not claim 60 FPS until measured; keep a 30 FPS fallback.
8. No public release until actual game boots, completes races and saves correctly on hardware. Preserve upstream attribution and noncommercial license.

Host-only unit tests:
```sh
cmake -S vita -B build-host-lab -DRNRR_HOST_TESTS=ON
cmake --build build-host-lab
ctest --test-dir build-host-lab --output-on-failure
```
