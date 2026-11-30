# Bubble verifier (WebAssembly)

The game-specific half of a claim check: replay a played game with Bubble's rules and list the
digestions the gifter must check the proof of work for. Built from the same rules source as the
core (`../core/src/sim.cpp`), once natively and once to `wasm32` with **no imports**, so the gifter
can run a game's verifier sandboxed. See `../docs/game-sdk-plan.md`.

```
./build.sh                                     # out/verify-native, out/bubble-verifier.wasm (+ sha256)
node compare.js out ../core/test/vectors.json  # native and wasm must agree byte for byte
```

ABI v1: exports `memory`, `alloc(len) -> ptr`, `abi_version() -> 1`, `verify(ptr, len) -> u64`
(`ptr << 32 | len` of the JSON result). Call `_initialize` once after instantiating.
Input `{"seed", "params", "record"}`; output as `checkGame` plus
`"digest": [[chunk, tick, stateHash32, nonce], ...]`. The verifier does not check proof of work:
the gifter does, with its own parameters.

The few WASI stdio calls libc links are defined in `wasm_abi.cpp` as traps, and libc++'s abort
hooks are overridden, so the module needs nothing from its host. `compare.js` fails if any
import appears.

Pin `JSON_INCLUDE` to the nlohmann_json the core uses (3.11.3) for a reproducible hash.
