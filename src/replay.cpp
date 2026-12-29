#include "replay.h"
#include "json.hpp"
#include <fstream>

using json = nlohmann::json;

static void patch_player_round(json& playerObj, int64_t seed, const PlayerReplayLog& log, bool won, bool disableGarbage) {
    auto& rep = playerObj["replay"];
    auto& opt = rep["options"];

    // 1. Set matching MINSTD seed & clean deterministic handling
    opt["seed"] = seed;
    opt["handling"]["arr"] = 0;
    opt["handling"]["das"] = 6;
    opt["handling"]["sdf"] = 41;
    opt["handling"]["may20g"] = false;
    opt["handling"]["irs"] = "off";
    opt["handling"]["ihs"] = "off";
    if (disableGarbage) opt["hasgarbage"] = false;

    // 2. Keep the first 3 setup events from the template (start, ige target, ige allow_targeting)
    json newEvents = json::array();
    for (int i = 0; i < 3 && i < (int)rep["events"].size(); i++) {
        newEvents.push_back(rep["events"][i]);
    }

    // 3. Append all recorded keydown / keyup events
    for (const auto& e : log.events) {
        newEvents.push_back({
            {"frame", e.frame},
            {"type",  e.type},
            {"data",  {{"key", e.key}, {"subframe", e.subframe}}}
        });
    }

    // 4. Append end event & frame count
    int endFrame = std::max(1, log.lastFrame + 1);
    newEvents.push_back({ {"frame", endFrame}, {"type", "end"}, {"data", json::object()} });

    rep["events"] = newEvents;
    rep["frames"] = endFrame;

    playerObj["alive"] = won;
    rep["gameoverreason"] = won ? "winner" : "topout";
}

bool save_ttrm_from_template(
    const std::string& templatePath,
    const std::string& outPath,
    int64_t seed,
    const PlayerReplayLog& p1Log,
    const PlayerReplayLog& p2Log,
    bool p1Won
) {
    std::ifstream in(templatePath);
    if (!in.is_open()) return false;

    json j;
    in >> j;

    // Trim away the empty disconnect Round 2 from the template
    if (j["replay"]["rounds"].size() > 1) {
        j["replay"]["rounds"] = json::array({ j["replay"]["rounds"][0] });
    }

    auto& r0 = j["replay"]["rounds"][0];
    // Disable garbage for first sync test (remove 'true' once matching TETR.IO garbage RNG / ige)
    patch_player_round(r0[0], seed, p1Log, p1Won, false);
    patch_player_round(r0[1], seed, p2Log, !p1Won, false);

    std::ofstream out(outPath);
    if (!out.is_open()) return false;
    out << j.dump();
    return true;
}