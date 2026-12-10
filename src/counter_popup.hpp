#pragma once

#include <Geode/Geode.hpp>

namespace magical {

enum class CounterTab {
    HUD,
    Macro,
    Settings
};

class CounterPopup : public geode::Popup<> {
protected:
    CounterTab m_activeTab = CounterTab::Macro;
    cocos2d::CCNode* m_contentLayer = nullptr;
    cocos2d::CCLabelBMFont* m_statusLabel = nullptr;

    bool setup() override;
    void switchTab(CounterTab tab);
    void rebuildTabContent();

    void buildHudTab(cocos2d::CCNode* parent);
    void buildMacroTab(cocos2d::CCNode* parent);
    void buildSettingsTab(cocos2d::CCNode* parent);

public:
    static CounterPopup* create();
};

} // namespace magical
