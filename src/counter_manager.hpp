#pragma once

#include "types.hpp"
#include <Geode/Geode.hpp>
#include <string>
#include <vector>
#include <filesystem>

namespace magical {

class CounterManager {
public:
    static CounterManager& get();

    ScanMode scanMode = ScanMode::Classic;
    AnalysisMode analysisMode = AnalysisMode::Balanced;

    bool isRecording = false;
    bool isWatching = false;
    int currentFrame = 0;
    int nextEventId = 1;
    int selectedEventIndex = 0;

    MacroData activeMacro;

    // Settings helpers
    int getConfiguredTps() const;
    bool isLegacyCountFps() const;
    bool isGd21Physics() const;
    bool showMarkers() const;
    bool showCounters() const;
    bool hideOtherLabels() const;

    // Core Counter actions (all unlocked)
    bool startRecording(int levelId, std::string& outMessage);
    void stopRecording();
    void recordInput(int frame, double subframeOffset, float x, float y, bool isPress, int activeMoves = 0);

    bool openAndImportMacro(const std::filesystem::path& path, std::string& outMessage);
    bool exportMacroToJson(const std::filesystem::path& path, std::string& outMessage) const;

    void analyzeMacro();
    void startWatching();
    void stopWatching();

    // Edit Clicks
    bool addClick(int frame, float x, float y, bool isPress = true, double subframeOffset = 0.0);
    bool editClick(int eventId, int newFrame, float newX, float newY, bool isPress);
    bool shiftClickFrame(int eventId, int deltaFrames);
    bool removeClick(int eventId);

    // Statistics & Advanced Tools
    FrameBucketStats calculateFrameCounts() const;
    AdvancedMetrics computeAdvancedMetrics() const;

    static const char* scanModeName(ScanMode mode);
    static const char* analysisModeName(AnalysisMode mode);

private:
    CounterManager() = default;
};

} // namespace magical
