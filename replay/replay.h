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

struct ReplayIgeEvent {
    int frame;              // Top-level confirmation frame
    int id;                 // Sequential per player (starts at 2)
    int arrivalFrame;       // data.frame
    std::string igeType;    // "interaction" or "interaction_confirm"
    int amt;                // Garbage lines sent
    int senderGameId;       // 3726 (p1) or 3725 (p2)
    int sentFrame;          // data.data.frame (frame sender hardDropped)
    int cid;                // Sequential attack ID from sender
    int iid;                // Sequential interaction ID
    int ackiid;             // Last confirmed iid on receiver
};

struct PlayerReplayLog {
    std::vector<ReplayEvent> events;
    std::vector<ReplayIgeEvent> iges;
    int lastFrame = 0;
    int nextIgeId = 2;
    int nextSentCid = 1;
    int lastAckIid = 0;

    void clear() {
        events.clear();
        iges.clear();
        lastFrame = 0;
        nextIgeId = 2;
        nextSentCid = 1;
        lastAckIid = 0;
    }

    // Record a bot turn cleanly (1 frame per key tap avoids subframe edge cases)
    // void record_turn(int startFrame, bool usedHold, const std::vector<std::string>& keys) {
    //     int f = startFrame;
    //     if (usedHold) {
    //         events.push_back({ f, "keydown", "hold", 0.0 });
    //         events.push_back({ f, "keyup",   "hold", 0.1 });
    //         f++;
    //     }
    //     for (const std::string& k : keys) {
    //         events.push_back({ f, "keydown", k, 0.0 });
    //         events.push_back({ f, "keyup",   k, 0.1 });
    //         f++;
    //     }
    //     lastFrame = f; // HardDrop happened on frame (lastFrame - 1)
    // }
    void record_turn(int startFrame, bool usedHold, const std::vector<std::string>& keys) {
        int softDrops = 0;
        for (const std::string& k : keys) {
            if (k == "softDrop") softDrops++;
        }
        double sdStep = (softDrops > 0) ? std::min(0.1, 0.9 / softDrops) : 0.0;
        double sub = 0.0;

        if (usedHold) {
            events.push_back({ startFrame, "keydown", "hold", sub });
            events.push_back({ startFrame, "keyup",   "hold", sub });
        }
        for (const std::string& k : keys) {
            if (k == "softDrop") {
                events.push_back({ startFrame, "keydown", k, sub });
                sub += sdStep;
                events.push_back({ startFrame, "keyup",   k, sub });
            } else {
                events.push_back({ startFrame, "keydown", k, sub });
                events.push_back({ startFrame, "keyup",   k, sub });
            }
        }
        lastFrame = startFrame + 1; // hardDrop happened on startFrame (use + 60/100 only for spacing in caller)
    }

    void record_incoming_garbage(int sendFrame, int senderGameId, int amt, int cid) {
        int arrivalFrame = sendFrame + 10;
        int confirmFrame = sendFrame + 10; // original 30
        lastAckIid = cid;

        iges.push_back({ confirmFrame, nextIgeId++, arrivalFrame, "interaction",
                         amt, senderGameId, sendFrame, cid, cid, lastAckIid });
        iges.push_back({ confirmFrame, nextIgeId++, arrivalFrame, "interaction_confirm",
                         amt, senderGameId, sendFrame, cid, cid, lastAckIid });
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