#include "counter_manager.hpp"
#include "counter_popup.hpp"
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <cmath>

using namespace geode::prelude;

class $modify(CounterBaseGameLayer, GJBaseGameLayer) {
    struct Fields {
        CCLabelBMFont* frameCounterLabel = nullptr;
        CCDrawNode* markerDrawNode = nullptr;
        double tickAccumulator = 0.0;
    };

    void update(float dt) {
        GJBaseGameLayer::update(dt);

        auto& mgr = magical::CounterManager::get();
        if (mgr.isRecording || mgr.isWatching) {
            mgr.currentFrame += 1;
            m_fields->tickAccumulator += static_cast<double>(dt);
        }

        if (!m_fields->frameCounterLabel && mgr.showCounters()) {
            auto lbl = CCLabelBMFont::create("Frame: 0", "bigFont.fnt");
            lbl->setScale(0.45f);
            lbl->setPosition({12.f, CCDirector::get()->getWinSize().height - 20.f});
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setID("magical-counter-frame-label"_spr);
            this->addChild(lbl, 100);
            m_fields->frameCounterLabel = lbl;
        }

        if (!m_fields->markerDrawNode && mgr.showMarkers()) {
            auto draw = CCDrawNode::create();
            draw->setID("magical-counter-markers"_spr);
            this->addChild(draw, 99);
            m_fields->markerDrawNode = draw;
        }

        if (m_fields->frameCounterLabel) {
            bool visible = mgr.showCounters() && (mgr.isRecording || mgr.isWatching);
            m_fields->frameCounterLabel->setVisible(visible);
            if (visible) {
                m_fields->frameCounterLabel->setString(
                    fmt::format("Frame: {}", mgr.currentFrame).c_str()
                );
            }
        }

        if (m_fields->markerDrawNode) {
            m_fields->markerDrawNode->clear();
            if (mgr.showMarkers() && (mgr.isRecording || mgr.isWatching)) {
                for (const auto& ev : mgr.activeMacro.events) {
                    if (std::abs(ev.frame - mgr.currentFrame) <= 2 && ev.isPress) {
                        m_fields->markerDrawNode->drawCircle(
                            {ev.x, ev.y},
                            10.f,
                            {0.2f, 0.9f, 1.0f, 0.35f},
                            1.5f,
                            {0.2f, 0.9f, 1.0f, 0.9f},
                            24
                        );
                    }
                }
            }
        }

        if (mgr.hideOtherLabels()) {
            for (auto* child : CCArrayExt<CCNode*>(this->getChildren())) {
                if (child != m_fields->frameCounterLabel) {
                    if (auto* bm = typeinfo_cast<CCLabelBMFont*>(child)) {
                        bm->setVisible(false);
                    }
                }
            }
        }
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto& mgr = magical::CounterManager::get();
        if (!mgr.isRecording) return;

        float px = 0.f;
        float py = 0.f;
        if (m_player1) {
            px = m_player1->getPositionX();
            py = m_player1->getPositionY();
        }

        double tps = static_cast<double>(std::max(10, mgr.getConfiguredTps()));
        double tickSec = 1.0 / tps;
        double subframe = std::fmod(m_fields->tickAccumulator, tickSec) / tickSec;

        mgr.recordInput(mgr.currentFrame, subframe, px, py, down, 0);
    }
};

class $modify(CounterPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        menu->setID("magical-counter-menu"_spr);

        auto btnSprite = ButtonSprite::create("MC");
        btnSprite->setScale(0.65f);
        auto openBtn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(CounterPlayLayer::onOpenMagicalCounter)
        );
        auto winSize = CCDirector::get()->getWinSize();
        openBtn->setPosition({winSize.width - 34.f, winSize.height - 24.f});

        menu->addChild(openBtn);
        this->addChild(menu, 101);

        return true;
    }

    void onOpenMagicalCounter(CCObject*) {
        if (auto popup = magical::CounterPopup::create()) {
            if (auto scene = CCDirector::get()->getRunningScene()) {
                scene->addChild(popup, 999);
            }
        }
    }
};
