#pragma once
#include <string>
#include <vector>
#include <cstdint>

struct ReplayEvent {
    int frame;
    std::string type; // "keydown" or "keyup"
    std::string key;
    double subframe = 0.0;
};

struct PlayerReplayLog {
    std::vector<ReplayEvent> events;
    int lastFrame = 0;

    void clear() {
        events.clear();
        lastFrame = 0;
    }

    // Record a bot turn cleanly (1 frame per key tap avoids subframe edge cases)
    void record_turn(int startFrame, bool usedHold, const std::vector<std::string>& keys) {
        int f = startFrame;
        if (usedHold) {
            events.push_back({ f, "keydown", "hold", 0.0 });
            events.push_back({ f, "keyup",   "hold", 0.1 });
            f++;
        }
        for (const std::string& k : keys) {
            events.push_back({ f, "keydown", k, 0.0 });
            events.push_back({ f, "keyup",   k, 0.1 });
            f++;
        }
        lastFrame = f;
    }
};

bool save_ttrm_from_template(
    const std::string& templatePath,
    const std::string& outPath,
    int64_t seed,
    const PlayerReplayLog& p1Log,
    const PlayerReplayLog& p2Log,
    bool p1Won
);