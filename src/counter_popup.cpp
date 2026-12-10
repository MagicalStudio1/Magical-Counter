#include "counter_popup.hpp"
#include "counter_manager.hpp"

using namespace geode::prelude;

namespace magical {

CounterPopup* CounterPopup::create() {
    auto ret = new CounterPopup();
    if (ret->initAnchored(460.f, 305.f)) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

bool CounterPopup::setup() {
    this->setTitle("Magical Counter");

    auto winSize = m_mainLayer->getContentSize();

    auto tabMenu = CCMenu::create();
    tabMenu->setPosition({winSize.width / 2.f, winSize.height - 46.f});

    auto hudBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("HUD"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    hudBtn->setTag(static_cast<int>(CounterTab::HUD));

    auto macroBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Macro"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    macroBtn->setTag(static_cast<int>(CounterTab::Macro));

    auto settingsBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Settings"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    settingsBtn->setTag(static_cast<int>(CounterTab::Settings));

    tabMenu->addChild(hudBtn);
    tabMenu->addChild(macroBtn);
    tabMenu->addChild(settingsBtn);
    tabMenu->alignItemsHorizontallyWithPadding(14.f);
    m_mainLayer->addChild(tabMenu);

    m_contentLayer = CCNode::create();
    m_contentLayer->setContentSize({winSize.width - 36.f, winSize.height - 104.f});
    m_contentLayer->setPosition({18.f, 34.f});
    m_mainLayer->addChild(m_contentLayer);

    m_statusLabel = CCLabelBMFont::create("Ready.", "chatFont.fnt");
    m_statusLabel->setScale(0.62f);
    m_statusLabel->setPosition({winSize.width / 2.f, 18.f});
    m_mainLayer->addChild(m_statusLabel);

    rebuildTabContent();
    return true;
}

void CounterPopup::switchTab(CounterTab tab) {
    m_activeTab = tab;
    rebuildTabContent();
}

void CounterPopup::rebuildTabContent() {
    m_contentLayer->removeAllChildren();
    switch (m_activeTab) {
        case CounterTab::HUD:
            buildHudTab(m_contentLayer);
            break;
        case CounterTab::Macro:
            buildMacroTab(m_contentLayer);
            break;
        case CounterTab::Settings:
            buildSettingsTab(m_contentLayer);
            break;
    }
}

void CounterPopup::buildHudTab(CCNode* parent) {
    auto& mgr = CounterManager::get();
    auto size = parent->getContentSize();
    auto adv = mgr.computeAdvancedMetrics();

    std::string info = fmt::format(
        "Markers: {} | Counters: {} | Hide Other Labels: {}",
        mgr.showMarkers() ? "ON" : "OFF",
        mgr.showCounters() ? "ON" : "OFF",
        mgr.hideOtherLabels() ? "ON" : "OFF"
    );
    auto lbl = CCLabelBMFont::create(info.c_str(), "chatFont.fnt");
    lbl->setScale(0.62f);
    lbl->setPosition({size.width / 2.f, size.height - 16.f});
    parent->addChild(lbl);

    std::string metricsText = fmt::format(
        "Moves Clicks: {} | Avg CBF: {:.3f} ms | Max Subframe: {:.4f} | Anomalies: {}",
        adv.clicksWithMoves, adv.avgCbfOffsetMs, adv.maxSubframeDelta, adv.subframeAnomalies
    );
    auto metricsLbl = CCLabelBMFont::create(metricsText.c_str(), "chatFont.fnt");
    metricsLbl->setScale(0.56f);
    metricsLbl->setPosition({size.width / 2.f, size.height - 38.f});
    parent->addChild(metricsLbl);

    auto menu = CCMenu::create();
    menu->setPosition({size.width / 2.f, size.height / 2.f - 18.f});

    auto openFileBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Open file"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    openFileBtn->setCallback([this](CCObject*) {
        std::string msg;
        auto inPath = Mod::get()->getSaveDir() / "macro_import.json";
        CounterManager::get().openAndImportMacro(inPath, msg);
        m_statusLabel->setString(msg.c_str());
        this->rebuildTabContent();
    });

    auto countMovesBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Count with moves"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    countMovesBtn->setCallback([this](CCObject*) {
        auto advMetrics = CounterManager::get().computeAdvancedMetrics();
        m_statusLabel->setString(
            fmt::format("Clicks synced with move triggers: {}", advMetrics.clicksWithMoves).c_str()
        );
        this->rebuildTabContent();
    });

    auto cbfBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Measure CBF"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    cbfBtn->setCallback([this](CCObject*) {
        auto advMetrics = CounterManager::get().computeAdvancedMetrics();
        m_statusLabel->setString(
            fmt::format("Average CBF timing offset: {:.3f} ms", advMetrics.avgCbfOffsetMs).c_str()
        );
        this->rebuildTabContent();
    });

    auto subframeBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Subframe Testing"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    subframeBtn->setCallback([this](CCObject*) {
        auto advMetrics = CounterManager::get().computeAdvancedMetrics();
        m_statusLabel->setString(
            fmt::format("Subframe test: max delta {:.4f}, anomalies {}", advMetrics.maxSubframeDelta, advMetrics.subframeAnomalies).c_str()
        );
        this->rebuildTabContent();
    });

    menu->addChild(openFileBtn);
    menu->addChild(countMovesBtn);
    menu->addChild(cbfBtn);
    menu->addChild(subframeBtn);
    menu->alignItemsInColumns(2, 2, 12.f, 12.f);
    parent->addChild(menu);
}

void CounterPopup::buildMacroTab(CCNode* parent) {
    auto& mgr = CounterManager::get();
    auto size = parent->getContentSize();

    auto topMenu = CCMenu::create();
    topMenu->setPosition({size.width / 2.f, size.height - 24.f});

    auto recBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(mgr.isRecording ? "Stop Rec" : "Record"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    recBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (m.isRecording) {
            m.stopRecording();
            m_statusLabel->setString("Recording stopped & analyzed.");
        } else {
            std::string msg;
            m.startRecording(0, msg);
            m_statusLabel->setString(msg.c_str());
        }
        this->rebuildTabContent();
    });

    auto analyzeBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Analyze"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    analyzeBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        m.analyzeMacro();
        m_statusLabel->setString(
            fmt::format("Analyzed {} events.", m.activeMacro.events.size()).c_str()
        );
        this->rebuildTabContent();
    });

    auto watchBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create(mgr.isWatching ? "Stop Watch" : "Watch"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    watchBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (m.isWatching) {
            m.stopWatching();
            m_statusLabel->setString("Watch stopped.");
        } else {
            m.startWatching();
            m_statusLabel->setString("Watching macro with frame counter...");
        }
        this->rebuildTabContent();
    });

    auto exportBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Export"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    exportBtn->setCallback([this](CCObject*) {
        std::string msg;
        auto outPath = Mod::get()->getSaveDir() / "macro_export.json";
        CounterManager::get().exportMacroToJson(outPath, msg);
        m_statusLabel->setString(msg.c_str());
    });

    topMenu->addChild(recBtn);
    topMenu->addChild(analyzeBtn);
    topMenu->addChild(watchBtn);
    topMenu->addChild(exportBtn);
    topMenu->alignItemsHorizontallyWithPadding(10.f);
    parent->addChild(topMenu);

    // Edit Clicks bar
    std::string selectedInfo = "Edit Clicks: No events recorded yet.";
    if (!mgr.activeMacro.events.empty()) {
        int idx = std::clamp(mgr.selectedEventIndex, 0, static_cast<int>(mgr.activeMacro.events.size()) - 1);
        const auto& ev = mgr.activeMacro.events[idx];
        selectedInfo = fmt::format(
            "Selected [{}/{}] ID:{} | Frame:{} | Hold:{}f | {}",
            idx + 1, mgr.activeMacro.events.size(), ev.id, ev.frame, ev.holdFrames,
            ev.isPress ? "PRESS" : "RELEASE"
        );
    }
    auto editInfoLbl = CCLabelBMFont::create(selectedInfo.c_str(), "chatFont.fnt");
    editInfoLbl->setScale(0.55f);
    editInfoLbl->setPosition({size.width / 2.f, size.height - 60.f});
    parent->addChild(editInfoLbl);

    auto editMenu = CCMenu::create();
    editMenu->setPosition({size.width / 2.f, size.height - 88.f});

    auto prevBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("< Prev"), this, menu_selector(CounterPopup::switchTab));
    prevBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (!m.activeMacro.events.empty()) {
            m.selectedEventIndex = (m.selectedEventIndex - 1 + static_cast<int>(m.activeMacro.events.size())) % static_cast<int>(m.activeMacro.events.size());
        }
        this->rebuildTabContent();
    });

    auto nextBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Next >"), this, menu_selector(CounterPopup::switchTab));
    nextBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (!m.activeMacro.events.empty()) {
            m.selectedEventIndex = (m.selectedEventIndex + 1) % static_cast<int>(m.activeMacro.events.size());
        }
        this->rebuildTabContent();
    });

    auto minusFrameBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("-1f"), this, menu_selector(CounterPopup::switchTab));
    minusFrameBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (!m.activeMacro.events.empty()) {
            int id = m.activeMacro.events[m.selectedEventIndex].id;
            m.shiftClickFrame(id, -1);
            m_statusLabel->setString("Shifted selected click -1 frame.");
        }
        this->rebuildTabContent();
    });

    auto plusFrameBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("+1f"), this, menu_selector(CounterPopup::switchTab));
    plusFrameBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (!m.activeMacro.events.empty()) {
            int id = m.activeMacro.events[m.selectedEventIndex].id;
            m.shiftClickFrame(id, +1);
            m_statusLabel->setString("Shifted selected click +1 frame.");
        }
        this->rebuildTabContent();
    });

    auto addBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("+Add"), this, menu_selector(CounterPopup::switchTab));
    addBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        int frame = m.activeMacro.events.empty() ? 10 : m.activeMacro.events.back().frame + 5;
        m.addClick(frame, 0.f, 0.f, true);
        m_statusLabel->setString("Added click event.");
        this->rebuildTabContent();
    });

    auto delBtn = CCMenuItemSpriteExtra::create(ButtonSprite::create("Delete"), this, menu_selector(CounterPopup::switchTab));
    delBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        if (!m.activeMacro.events.empty()) {
            int id = m.activeMacro.events[m.selectedEventIndex].id;
            m.removeClick(id);
            m_statusLabel->setString("Deleted selected click.");
        }
        this->rebuildTabContent();
    });

    editMenu->addChild(prevBtn);
    editMenu->addChild(nextBtn);
    editMenu->addChild(minusFrameBtn);
    editMenu->addChild(plusFrameBtn);
    editMenu->addChild(addBtn);
    editMenu->addChild(delBtn);
    editMenu->alignItemsHorizontallyWithPadding(6.f);
    parent->addChild(editMenu);

    // Counts frame buckets
    auto stats = mgr.calculateFrameCounts();
    std::string countsText = fmt::format(
        "Counts (Total: {}) -> 1f:{} | 2f:{} | 3f:{} | 4f:{} | 5-6f:{} | 7-8f:{} | 9-12f:{} | 13+f:{}",
        stats.totalClicks, stats.f1, stats.f2, stats.f3, stats.f4,
        stats.f5_6, stats.f7_8, stats.f9_12, stats.f13_plus
    );
    auto countsLbl = CCLabelBMFont::create(countsText.c_str(), "chatFont.fnt");
    countsLbl->setScale(0.54f);
    countsLbl->setPosition({size.width / 2.f, 22.f});
    parent->addChild(countsLbl);
}

void CounterPopup::buildSettingsTab(CCNode* parent) {
    auto& mgr = CounterManager::get();
    auto size = parent->getContentSize();

    auto modeLbl = CCLabelBMFont::create(
        fmt::format(
            "Scan: {} | Analysis: {} | TPS: {} | LegacyFPS: {} | GD2.1: {}",
            CounterManager::scanModeName(mgr.scanMode),
            CounterManager::analysisModeName(mgr.analysisMode),
            mgr.getConfiguredTps(),
            mgr.isLegacyCountFps() ? "ON" : "OFF",
            mgr.isGd21Physics() ? "ON" : "OFF"
        ).c_str(),
        "chatFont.fnt"
    );
    modeLbl->setScale(0.54f);
    modeLbl->setPosition({size.width / 2.f, size.height - 24.f});
    parent->addChild(modeLbl);

    auto menu = CCMenu::create();
    menu->setPosition({size.width / 2.f, size.height / 2.f - 10.f});

    auto cycleScanBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Cycle Scan Mode"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    cycleScanBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        int next = (static_cast<int>(m.scanMode) + 1) % 3;
        m.scanMode = static_cast<ScanMode>(next);
        m.analyzeMacro();
        m_statusLabel->setString(fmt::format("Scan mode: {}", CounterManager::scanModeName(m.scanMode)).c_str());
        this->rebuildTabContent();
    });

    auto cycleAnalysisBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Cycle Analysis Mode"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    cycleAnalysisBtn->setCallback([this](CCObject*) {
        auto& m = CounterManager::get();
        int next = (static_cast<int>(m.analysisMode) + 1) % 3;
        m.analysisMode = static_cast<AnalysisMode>(next);
        m.analyzeMacro();
        m_statusLabel->setString(fmt::format("Analysis mode: {}", CounterManager::analysisModeName(m.analysisMode)).c_str());
        this->rebuildTabContent();
    });

    auto geodeSettingsBtn = CCMenuItemSpriteExtra::create(
        ButtonSprite::create("Geode Settings"),
        this,
        menu_selector(CounterPopup::switchTab)
    );
    geodeSettingsBtn->setCallback([](CCObject*) {
        openSettingsPopup(Mod::get());
    });

    menu->addChild(cycleScanBtn);
    menu->addChild(cycleAnalysisBtn);
    menu->addChild(geodeSettingsBtn);
    menu->alignItemsHorizontallyWithPadding(10.f);
    parent->addChild(menu);
}

} // namespace magical
