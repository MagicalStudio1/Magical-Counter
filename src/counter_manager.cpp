#include "counter_manager.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

using namespace geode::prelude;

namespace magical {

CounterManager& CounterManager::get() {
    static CounterManager instance;
    return instance;
}

int CounterManager::getConfiguredTps() const {
    int tps = static_cast<int>(Mod::get()->getSettingValue<int64_t>("fps"));
    return std::clamp(tps, 10, 100000);
}

bool CounterManager::isLegacyCountFps() const {
    return Mod::get()->getSettingValue<bool>("legacy-count-fps");
}

bool CounterManager::isGd21Physics() const {
    return Mod::get()->getSettingValue<bool>("gd21-physics");
}

bool CounterManager::showMarkers() const {
    return Mod::get()->getSettingValue<bool>("markers");
}

bool CounterManager::showCounters() const {
    return Mod::get()->getSettingValue<bool>("counters");
}

bool CounterManager::hideOtherLabels() const {
    return Mod::get()->getSettingValue<bool>("hide-other-labels");
}

bool CounterManager::startRecording(int levelId, std::string& outMessage) {
    activeMacro = MacroData{};
    activeMacro.name = "Level " + std::to_string(levelId) + " Macro";
    activeMacro.levelId = levelId;
    activeMacro.recordingTps = getConfiguredTps();
    activeMacro.gd21Physics = isGd21Physics();

    isRecording = true;
    isWatching = false;
    currentFrame = 0;
    nextEventId = 1;
    selectedEventIndex = 0;

    outMessage = fmt::format("Recording started at {} TPS.", activeMacro.recordingTps);
    return true;
}

void CounterManager::stopRecording() {
    isRecording = false;
    analyzeMacro();
}

void CounterManager::recordInput(int frame, double subframeOffset, float x, float y, bool isPress, int activeMoves) {
    if (!isRecording) return;

    int effectiveFrame = frame;
    if (isLegacyCountFps() && (activeMacro.recordingTps == 60 || activeMacro.recordingTps == 120)) {
        int scale = 240 / activeMacro.recordingTps;
        effectiveFrame = frame * std::max(1, scale);
    }

    MacroEvent ev;
    ev.id = nextEventId++;
    ev.frame = effectiveFrame;
    ev.subframeOffset = std::clamp(subframeOffset, 0.0, 0.999999);
    ev.x = x;
    ev.y = y;
    ev.isPress = isPress;
    ev.moveTriggerCount = activeMoves;
    activeMacro.events.push_back(ev);
}

bool CounterManager::openAndImportMacro(const std::filesystem::path& path, std::string& outMessage) {
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        outMessage = fmt::format("File not found: {}", path.filename().string());
        return false;
    }

    std::stringstream buffer;
    buffer << ifs.rdbuf();
    auto parsed = matjson::parse(buffer.str());
    if (!parsed) {
        outMessage = "Invalid JSON macro format.";
        return false;
    }

    auto root = parsed.unwrap();
    MacroData imported;
    imported.name = root.get<std::string>("name").unwrapOr("Imported Macro");
    imported.levelId = root.get<int>("levelId").unwrapOr(0);
    imported.recordingTps = root.get<int>("recordingTps").unwrapOr(240);
    imported.gd21Physics = root.get<bool>("gd21Physics").unwrapOr(false);

    if (auto eventsArr = root.get<std::vector<matjson::Value>>("events")) {
        int idCounter = 1;
        for (const auto& item : eventsArr.unwrap()) {
            MacroEvent ev;
            ev.id = idCounter++;
            ev.frame = item.get<int>("frame").unwrapOr(0);
            ev.subframeOffset = item.get<double>("subframeOffset").unwrapOr(0.0);
            ev.x = static_cast<float>(item.get<double>("x").unwrapOr(0.0));
            ev.y = static_cast<float>(item.get<double>("y").unwrapOr(0.0));
            ev.isPress = item.get<bool>("isPress").unwrapOr(true);
            ev.moveTriggerCount = item.get<int>("moveTriggerCount").unwrapOr(0);
            imported.events.push_back(ev);
        }
    }

    activeMacro = std::move(imported);
    nextEventId = static_cast<int>(activeMacro.events.size()) + 1;
    selectedEventIndex = 0;
    analyzeMacro();

    outMessage = fmt::format("Loaded '{}' ({} events).", activeMacro.name, activeMacro.events.size());
    return true;
}

bool CounterManager::exportMacroToJson(const std::filesystem::path& path, std::string& outMessage) const {
    matjson::Value root = matjson::Value::object();
    root.set("name", activeMacro.name);
    root.set("levelId", activeMacro.levelId);
    root.set("recordingTps", activeMacro.recordingTps);
    root.set("gd21Physics", activeMacro.gd21Physics);

    std::vector<matjson::Value> arr;
    arr.reserve(activeMacro.events.size());
    for (const auto& ev : activeMacro.events) {
        matjson::Value obj = matjson::Value::object();
        obj.set("frame", ev.frame);
        obj.set("subframeOffset", ev.subframeOffset);
        obj.set("x", ev.x);
        obj.set("y", ev.y);
        obj.set("isPress", ev.isPress);
        obj.set("holdFrames", ev.holdFrames);
        obj.set("moveTriggerCount", ev.moveTriggerCount);
        arr.push_back(obj);
    }
    root.set("events", arr);

    std::ofstream ofs(path);
    if (!ofs.is_open()) {
        outMessage = "Cannot write export file.";
        return false;
    }
    ofs << root.dump(4);
    outMessage = fmt::format("Exported to {}", path.filename().string());
    return true;
}

void CounterManager::analyzeMacro() {
    auto& evs = activeMacro.events;
    std::sort(evs.begin(), evs.end(), [](const MacroEvent& a, const MacroEvent& b) {
        if (a.frame != b.frame) return a.frame < b.frame;
        if (std::abs(a.subframeOffset - b.subframeOffset) > 1e-6) {
            return a.subframeOffset < b.subframeOffset;
        }
        return a.id < b.id;
    });

    int toleranceFrames = 0;
    if (scanMode == ScanMode::Loose) toleranceFrames = 1;
    if (analysisMode == AnalysisMode::Fast) toleranceFrames = std::max(toleranceFrames, 1);

    for (size_t i = 0; i < evs.size(); ++i) {
        evs[i].holdFrames = 0;
        if (evs[i].isPress) {
            for (size_t j = i + 1; j < evs.size(); ++j) {
                if (!evs[j].isPress) {
                    int diff = evs[j].frame - evs[i].frame;
                    if (analysisMode == AnalysisMode::Precision) {
                        evs[i].holdFrames = std::max(0, diff);
                    } else {
                        evs[i].holdFrames = std::max(0, diff - toleranceFrames);
                    }
                    break;
                }
            }
        }
    }
}

void CounterManager::startWatching() {
    isRecording = false;
    isWatching = true;
    currentFrame = 0;
}

void CounterManager::stopWatching() {
    isWatching = false;
}

bool CounterManager::addClick(int frame, float x, float y, bool isPress, double subframeOffset) {
    MacroEvent ev;
    ev.id = nextEventId++;
    ev.frame = std::max(0, frame);
    ev.subframeOffset = std::clamp(subframeOffset, 0.0, 0.999999);
    ev.x = x;
    ev.y = y;
    ev.isPress = isPress;
    activeMacro.events.push_back(ev);
    analyzeMacro();
    return true;
}

bool CounterManager::editClick(int eventId, int newFrame, float newX, float newY, bool isPress) {
    for (auto& ev : activeMacro.events) {
        if (ev.id == eventId) {
            ev.frame = std::max(0, newFrame);
            ev.x = newX;
            ev.y = newY;
            ev.isPress = isPress;
            analyzeMacro();
            return true;
        }
    }
    return false;
}

bool CounterManager::shiftClickFrame(int eventId, int deltaFrames) {
    for (auto& ev : activeMacro.events) {
        if (ev.id == eventId) {
            ev.frame = std::max(0, ev.frame + deltaFrames);
            analyzeMacro();
            return true;
        }
    }
    return false;
}

bool CounterManager::removeClick(int eventId) {
    auto& evs = activeMacro.events;
    auto it = std::remove_if(evs.begin(), evs.end(), [eventId](const MacroEvent& ev) {
        return ev.id == eventId;
    });
    if (it == evs.end()) return false;
    evs.erase(it, evs.end());
    if (selectedEventIndex >= static_cast<int>(evs.size())) {
        selectedEventIndex = std::max(0, static_cast<int>(evs.size()) - 1);
    }
    analyzeMacro();
    return true;
}

FrameBucketStats CounterManager::calculateFrameCounts() const {
    FrameBucketStats stats;
    std::vector<int> pressFrames;
    pressFrames.reserve(activeMacro.events.size());

    for (const auto& ev : activeMacro.events) {
        if (ev.isPress) {
            pressFrames.push_back(ev.frame);
        }
    }

    stats.totalClicks = static_cast<int>(pressFrames.size());
    if (pressFrames.size() < 2) return stats;

    for (size_t i = 1; i < pressFrames.size(); ++i) {
        int gap = std::max(1, pressFrames[i] - pressFrames[i - 1]);
        if (gap == 1) stats.f1++;
        else if (gap == 2) stats.f2++;
        else if (gap == 3) stats.f3++;
        else if (gap == 4) stats.f4++;
        else if (gap >= 5 && gap <= 6) stats.f5_6++;
        else if (gap >= 7 && gap <= 8) stats.f7_8++;
        else if (gap >= 9 && gap <= 12) stats.f9_12++;
        else stats.f13_plus++;
    }

    return stats;
}

AdvancedMetrics CounterManager::computeAdvancedMetrics() const {
    AdvancedMetrics metrics;
    if (activeMacro.events.empty()) return metrics;

    double tps = static_cast<double>(std::max(10, activeMacro.recordingTps));
    double tickDurationMs = 1000.0 / tps;
    double sumCbfMs = 0.0;
    int pressCount = 0;

    for (size_t i = 0; i < activeMacro.events.size(); ++i) {
        const auto& ev = activeMacro.events[i];
        if (ev.moveTriggerCount > 0) {
            metrics.clicksWithMoves++;
        }
        if (ev.isPress) {
            pressCount++;
            sumCbfMs += ev.subframeOffset * tickDurationMs;
        }
        if (i > 0) {
            double delta = std::abs(ev.subframeOffset - activeMacro.events[i - 1].subframeOffset);
            metrics.maxSubframeDelta = std::max(metrics.maxSubframeDelta, delta);
            if (ev.frame == activeMacro.events[i - 1].frame && delta < 0.05) {
                metrics.subframeAnomalies++;
            }
        }
    }

    if (pressCount > 0) {
        metrics.avgCbfOffsetMs = sumCbfMs / static_cast<double>(pressCount);
    }
    return metrics;
}

const char* CounterManager::scanModeName(ScanMode mode) {
    switch (mode) {
        case ScanMode::Classic: return "Classic";
        case ScanMode::Strict: return "Strict";
        case ScanMode::Loose: return "Loose";
    }
    return "Classic";
}

const char* CounterManager::analysisModeName(AnalysisMode mode) {
    switch (mode) {
        case AnalysisMode::Balanced: return "Balanced";
        case AnalysisMode::Precision: return "Precision";
        case AnalysisMode::Fast: return "Fast";
    }
    return "Balanced";
}

} // namespace magical
