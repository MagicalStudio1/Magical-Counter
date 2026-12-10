#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace magical {

enum class ScanMode {
    Classic,
    Strict,
    Loose
};

enum class AnalysisMode {
    Balanced,
    Precision,
    Fast
};

struct MacroEvent {
    int id = 0;
    int frame = 0;
    double subframeOffset = 0.0; // [0.0, 1.0) within tick
    float x = 0.f;
    float y = 0.f;
    bool isPress = true;
    int holdFrames = 0;
    int moveTriggerCount = 0;
    std::string note;
};

struct MacroData {
    std::string name = "Untitled Macro";
    int levelId = 0;
    int recordingTps = 240;
    bool gd21Physics = false;
    std::vector<MacroEvent> events;
};

struct FrameBucketStats {
    int f1 = 0;
    int f2 = 0;
    int f3 = 0;
    int f4 = 0;
    int f5_6 = 0;
    int f7_8 = 0;
    int f9_12 = 0;
    int f13_plus = 0;
    int totalClicks = 0;
};

struct AdvancedMetrics {
    int clicksWithMoves = 0;
    double avgCbfOffsetMs = 0.0;
    double maxSubframeDelta = 0.0;
    int subframeAnomalies = 0;
};

} // namespace magical
