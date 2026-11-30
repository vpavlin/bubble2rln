#include "verify_core.h"
#include "sim.h"

using nlohmann::json;

namespace bubble {

static std::string fail(const std::string& why) { return json{{"ok", false}, {"reason", why}}.dump(); }

std::string verifyJson(const std::string& in) {
    json j = json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return fail("input is not a JSON object");
    if (!j.contains("seed") || !j["seed"].is_string()) return fail("no seed");
    const std::string seed = j["seed"].get<std::string>();
    if (seed.size() != 64 || seed.find_first_not_of("0123456789abcdef") != std::string::npos) return fail("bad seed");
    Params p;
    if (!j.contains("params") || !Params::fromJson(j["params"], p)) return fail("bad params");
    if (!j.contains("record")) return fail("no record");
    const json& rj = j["record"];
    if (rj.is_object() && rj.contains("seed") && rj["seed"] != seed) return fail("the record is for another seed");
    Record rec;
    std::string why;
    if (!Record::fromJson(rj, rec, why)) return fail(why);
    std::vector<Queued> queued;
    json out = replay(seed, p, rec, &queued);
    if (!out.value("ok", false)) return out.dump();
    if (queued.size() != rec.digests.size()) return fail("digestions do not match the game");
    json dg = json::array();
    for (size_t i = 0; i < rec.digests.size(); i++) {
        const auto& [t, chunk, nonce] = rec.digests[i];
        (void)t;
        if (chunk < 0 || chunk > 0xffffffffll) return fail("bad chunk");
        dg.push_back({chunk, queued[i].tick, queued[i].hash, nonce});
    }
    out["digest"] = std::move(dg);
    return out.dump();
}

}
