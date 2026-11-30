#!/usr/bin/env bash
# Build the Bubble verifier natively and to wasm32 (no imports), from the same rules source.
set -euo pipefail
cd "$(dirname "$0")"
NJ=${JSON_INCLUDE:-$(nix build --no-link --print-out-paths nixpkgs#nlohmann_json)/include}
# core/test/run.sh uses 3.11.3; JSON_INCLUDE=... pins it
WCC=${WASM_CXX:-$(nix build --no-link --print-out-paths nixpkgs#pkgsCross.wasi32.stdenv.cc)/bin/wasm32-unknown-wasip1-clang++}
LLD=${LLD_BIN:-$(nix build --no-link --print-out-paths nixpkgs#lld_21)/bin}
export PATH="$LLD:$PATH"
CXXLIB=${WASM_CXXLIB:-$(nix build --no-link --print-out-paths nixpkgs#pkgsCross.wasi32.llvmPackages_21.libcxx)/lib}
OUT=${OUT:-out}
mkdir -p "$OUT"
SRC="verify_core.cpp ../core/src/sim.cpp"
g++ -O2 -std=c++17 -Wall -I../core/src -I"$NJ" $SRC native_main.cpp -o "$OUT/verify-native"
"$WCC" -O2 -std=c++17 -fno-exceptions -DJSON_NOEXCEPTION -DNDEBUG -I../core/src -I"$NJ" \
    -mexec-model=reactor -L"$CXXLIB" -Wl,--no-entry -Wl,--strip-all ${EXTRA_LDFLAGS:-} -Wl,--initial-memory=1048576 -Wl,--max-memory=67108864 \
    $SRC wasm_abi.cpp -o "$OUT/bubble-verifier.wasm"
sha256sum "$OUT/bubble-verifier.wasm"
