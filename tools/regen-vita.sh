#!/usr/bin/env bash
# Local generation from the verified payload and the committed patch table.
# No ROM or generated files are published.
set -euo pipefail
cd "$(dirname "$0")/.."
test "$#" -eq 1 || { echo 'Usage: bash tools/regen-vita.sh /path/to/game.sfc'; exit 2; }
ROM="$(realpath "$1")"
bash tools/apply_patches.sh
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
python3 - "$ROM" "$TMP/stock.sfc" <<'PY'
import hashlib, pathlib, sys
b=pathlib.Path(sys.argv[1]).read_bytes()
if len(b)==1049088: b=b[512:]
if len(b)!=1048576 or hashlib.sha256(b).hexdigest()!='9d721753301278325c851f1843d669a697aed757dcf6495a31fc31ddf664b182':
    sys.exit('Unsupported USA ROM payload')
pathlib.Path(sys.argv[2]).write_bytes(b)
PY
cc -std=c11 -O2 -Isrc vita/game/patch_rom_host.c src/rnrr_rompatch.c -o "$TMP/patch"
"$TMP/patch" "$TMP/stock.sfc" "$TMP/patched.sfc"
python3 tools/rebind_profile.py recomp/tier2_coverage.json "$TMP/profile.json" "$TMP/patched.sfc"
. tools/buildflags.sh
python3 snesrecomp/tools/build_native_analyzer.py
python3 snesrecomp/tools/v2_emit.py --rom "$TMP/patched.sfc" --cfg-dir recomp --out-dir src/gen --cfg-roots --no-host-root-scan --historical-profile-manifest "$TMP/profile.json"
python3 tools/apply_overrides.py --gen-dir src/gen
python3 snesrecomp/tools/v2_sync_funcs_h.py --cfg-dir recomp --out recomp/funcs.h
