#include "replay.h"
#include "json.hpp"
#include <fstream>

using json = nlohmann::json;



static void patch_player_round(json& playerObj, int64_t seed, const PlayerReplayLog& log, bool won) {
    auto& rep = playerObj["replay"];
    auto& opt = rep["options"];

    // 1. Set matching MINSTD seed & deterministic handling (with garbage ON)
    opt["seed"] = seed;
    opt["hasgarbage"] = true;
    opt["handling"]["arr"] = 0;
    opt["handling"]["das"] = 6;
    opt["handling"]["sdf"] = 41;
    opt["handling"]["may20g"] = false;
    opt["handling"]["irs"] = "off";
    opt["handling"]["ihs"] = "off";
    opt["handling"]["dcd"] = 0;
    opt["handling"]["safelock"] = false;
    opt["handling"]["cancel"] = false;

    // 2. Keep the first 3 setup events from template (start, target, allow_targeting)
    json newEvents = json::array();
    for (int i = 0; i < 3 && i < (int)rep["events"].size(); i++) {
        newEvents.push_back(rep["events"][i]);
    }

    // 3. Collect all gameplay key events + incoming garbage IGE events
    std::vector<json> actionEvents;
    actionEvents.reserve(log.events.size() + log.iges.size());

    int maxEventFrame = log.lastFrame;

    for (const auto& e : log.events) {
        actionEvents.push_back({
            {"frame", e.frame},
            {"type",  e.type},
            {"data",  {{"key", e.key}, {"subframe", e.subframe}}}
        });
    }

    for (const auto& g : log.iges) {
        maxEventFrame = std::max(maxEventFrame, g.frame);
        actionEvents.push_back({
            {"frame", g.frame},
            {"type",  "ige"},
            {"data", {
                {"id",    g.id},
                {"frame", g.arrivalFrame},
                {"type",  g.igeType},
                {"data", {
                    {"type",   "garbage"},
                    {"amt",    g.amt},
                    {"gameid", g.senderGameId},
                    {"frame",  g.sentFrame},
                    {"cid",    g.cid},
                    {"iid",    g.iid},
                    {"ackiid", g.ackiid},
                    {"x", 4}, {"y", 36}, {"size", 1}
                }}
            }}
        });
    }

    // 4. Sort chronologically by frame (stable_sort keeps keydown/keyup order on same frame!)
    std::stable_sort(actionEvents.begin(), actionEvents.end(),
        [](const json& a, const json& b) {
            int fa = a["frame"].get<int>();
            int fb = b["frame"].get<int>();
            if (fa != fb) return fa < fb;

            bool aIge = (a["type"].get<std::string>() == "ige");
            bool bIge = (b["type"].get<std::string>() == "ige");
            if (aIge != bIge) return aIge; // "ige" before "keydown"/"keyup"

            return false;
        });


    for (const auto& ev : actionEvents) {
        newEvents.push_back(ev);
    }

    // 5. Append end event strictly after the last key or IGE frame
    int endFrame = std::max(1, maxEventFrame + 1);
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
    patch_player_round(r0[0], seed, p1Log, p1Won);
    patch_player_round(r0[1], seed, p2Log, !p1Won);

    std::ofstream out(outPath);
    if (!out.is_open()) return false;
    out << j.dump();
    return true;
}