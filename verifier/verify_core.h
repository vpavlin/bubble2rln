#pragma once
// The game-specific half of a claim check, built twice from the same source: natively (tests,
// the core) and to wasm32 for the gifter, which runs it sandboxed (docs/game-sdk-plan.md).
#include <string>
namespace bubble {
// in:  {"seed": hex, "params": {...}, "record": {...}}
// out: {"ok", "reason", "ticks", "body", "chunks", "deaths", "hash", ["score", "endless", "ended"],
//       "digest": [[chunk, tick, stateHash32, nonce], ...]}  (one per digestion, record order)
// The gifter checks each digest entry's proof of work itself (argon2id, its own parameters).
std::string verifyJson(const std::string& in);
}
