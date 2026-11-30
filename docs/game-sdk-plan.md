# Game SDK: other games claim RLN memberships through the gifter

Status: plan (2026-11-30). Nothing below is built yet.

## Goal

Anyone can build a Basecamp game that ends in an RLN membership claim, the way Bubble does.
Our gifter only serves games we have reviewed and put on an allowlist. The gifter never runs
a game author's native code: each game ships its rules check as a WebAssembly verifier,
and the gifter runs it in a sandbox.

## Who does what

| Part | Written by | Runs where | Trusted? |
|---|---|---|---|
| Game rules + view (C++ core, QML) | game author | player's Basecamp | no |
| `game_claim` SDK module (keys, beacon seed, digestion PoW, claim, scores, leaderboard) | us | player's Basecamp | ours |
| Verifier (`.wasm`, the game's replay) | game author, reviewed by us | gifter, sandboxed | reviewed, pinned by hash |
| Gifter auth provider (beacon, PoW, nullifier, caps, allowlist) | us | VPS | ours |

## Why WASM and not a container

A game core is a native Basecamp module: Qt, the Logos runtime, its own dependencies. Running it
in a container (no network, read-only, rootless, seccomp) cuts most risk, but it is still
someone else's native code next to the payer wallet, and the image is large and slow to review.

The verifier only needs one pure function: replay a record and say what happened. That is
what WASM is for:

- no imports at all: no files, network or clock; the only way out is the return value;
- deterministic: the rules are integer-only (Bubble's `sim.cpp` uses no floats);
- bounded: wasmtime fuel (instruction budget) and a memory cap per call;
- small: the hash in the allowlist pins exactly the code we reviewed.

The game author compiles the same rules source twice: natively into their core (for play)
and to `wasm32` (for the gifter). Test vectors (like `core/test/vectors.json`) prove both agree.

## Split of the check

The heavy, generic part stays native and ours; the WASM does only the game-specific part.

1. Gifter (ours): parse the claim, check the beacon block is recent and real, the player key
   signature, the game id is on the allowlist, the nullifier is unused, caps not reached.
2. WASM (theirs): `verify(seed, params, record) -> result`. Replays the game and returns
   `{ok, reason, ticks, score, digest: [{chunk, tick, stateHash}...]}`: the list of
   digestion work items the game says the player earned.
3. Gifter (ours): check every argon2id digestion proof against `digest` with the PoW
   parameters from the allowlist entry (not from the game), and that the count and play time
   meet the entry's minimums.

So a malicious verifier can at most claim "this game was won". It cannot skip the PoW price,
the beacon, the nullifier or the caps. That is the review's backstop.

### WASM ABI (v1)

- Exports: `memory`, `alloc(len) -> ptr`, `verify(inPtr, inLen) -> u64` (high 32 bits ptr,
  low 32 bits len of a JSON result in linear memory).
- Input: JSON `{"seed": hex, "params": {...}, "record": {...}}`.
- No imports. A module that declares any import is refused at load.
- Limits: fuel ≈ 10× Bubble's longest replay, 64 MiB memory, one call per claim; out of fuel
  = refused.

## Allowlist entry

```json
{
  "game": "bubble",
  "rulesVersion": 4,
  "verifierSha256": "…",
  "pow": {"bits": 10, "memKiB": 8192},
  "minChunks": 58,
  "minTicks": 3600,
  "perHour": 6,
  "total": 200
}
```

- A global cap across all games sits above the per-game caps, so adding games does not grow issuance.
- Nullifiers are kept per game.
- A new game version means a new `verifierSha256` entry. The old one stays valid until we remove it.

## Review (what "allowlisted" means)

1. Someone plays it: is a win human-scale effort? Target ≈ a Bubble win (2–3 min plus digestion).
2. A bot test: a simple scripted player must not win much faster than a person.
3. The verifier: built from the published source and reproducible to the same hash. Native and
   WASM agree on the test vectors. It has no imports.
4. The PoW price and minimums are set by us in the allowlist entry, not by the game.

## Steps

1. **Bubble verifier as WASM.** Compile `sim.cpp` + the replay half of `check.cpp` to wasm32
   (wasi-sdk/clang, no imports). Run it under wasmtime against `vectors.json` and real
   recorded games. This step proves the approach.
2. **Gifter auth provider.** Load the allowlist and run the WASM per game, with the native PoW/beacon
   checks. Bubble moves onto it with no visible change for players.
3. **`game_claim` SDK module.** Extract claim, beacon, PoW digestion, scores and leaderboard from
   `bubble_core`. Bubble depends on it.
4. **Second game.** An original maze chase (small player hunted by big tech and governments,
   grows on community work) built on the SDK, and put through the review ourselves.
5. **For outside authors.** A guide, a minimal example game, and a submission template.

## Open

- Should the same WASM also check scores for the leaderboard, so other players can verify any game's score?
  (Likely yes, since a player can run wasmtime as well, but it is not needed for claims.)
- Global cap size and per-game defaults.
- Where the allowlist is published (signed file next to the gifter, so games can show "eligible").
