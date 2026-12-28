#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <chrono>
#include <cstdio>
#include "trainer.hpp"

using namespace geode::prelude;

class CPSLabLayer : public CCLayerColor {
    using Clock = std::chrono::steady_clock;
    Clock::time_point m_start{};
    cps::Trainer m_trainer;
    CCLabelBMFont* m_goal = nullptr;
    CCLabelBMFont* m_info = nullptr;
    CCLabelBMFont* m_status = nullptr;
    CCLabelBMFont* m_best = nullptr;
    CCMenuItemSpriteExtra* m_startButton = nullptr;
    CCMenuItemSpriteExtra* m_target = nullptr;
    CCMenuItemSpriteExtra* m_next = nullptr;
    CCMenuItemSpriteExtra* m_reset = nullptr;

    CCLabelBMFont* label(const char* value, float x, float y, float scale) {
        auto result = CCLabelBMFont::create(value, "bigFont.fnt");
        result->setScale(scale);
        result->setPosition({x, y});
        addChild(result);
        return result;
    }
    CCMenuItemSpriteExtra* button(CCMenu* menu, char const* title, float x,
                                  float y, float scale, SEL_MenuHandler action) {
        auto sprite = ButtonSprite::create(title);
        sprite->setScale(scale);
        auto item = CCMenuItemSpriteExtra::create(sprite, this, action);
        item->setPosition({x,y});
        menu->addChild(item);
        return item;
    }
    double seconds() const {
        return std::chrono::duration<double>(Clock::now() - m_start).count();
    }
    void refresh() {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "DEFI %02d / 21   |   %d CPS",
                      m_trainer.stage, m_trainer.stage);
        m_goal->setString(buf);
        std::snprintf(buf, sizeof(buf), "CLICS %d / %d   |   TEMPS %.1fs   |   CPS %d",
                      m_trainer.clicks, m_trainer.stage * 3,
                      cps::Trainer::duration - m_trainer.elapsed, m_trainer.liveCps());
        m_info->setString(buf);
        std::snprintf(buf, sizeof(buf), "Record moyen : %.1f CPS", m_trainer.best);
        m_best->setString(buf);
        using P = cps::Phase;
        auto p = m_trainer.phase;
        m_startButton->setVisible(p == P::Ready || p == P::Failed);
        m_startButton->setEnabled(p == P::Ready || p == P::Failed);
        m_target->setVisible(p == P::Running);
        m_target->setEnabled(p == P::Running);
        m_next->setVisible(p == P::Passed);
        m_next->setEnabled(p == P::Passed);
        m_reset->setVisible(p != P::Running);
        m_reset->setEnabled(p != P::Running);
        switch (p) {
            case P::Ready: m_status->setString("3 secondes pour atteindre le score !"); break;
            case P::Running: m_status->setString("CLIQUE LE PLUS VITE POSSIBLE !"); break;
            case P::Passed: m_status->setString("REUSSI !"); break;
            case P::Failed: m_status->setString("REESSAIE !"); break;
            case P::Complete: m_status->setString("21 CPS : TOUS LES DEFIS TERMINES !"); break;
        }
        m_status->setColor(p == P::Passed || p == P::Complete ? ccColor3B{110,255,170}
            : p == P::Failed ? ccColor3B{255,130,130} : ccColor3B{255,255,255});
    }
    void tick(float) {
        if (m_trainer.phase != cps::Phase::Running) return;
        m_trainer.update(seconds());
        refresh();
    }
    void onStart(CCObject*) {
        m_trainer.start();
        m_start = Clock::now();
        refresh();
    }
    void onClick(CCObject*) {
        if (m_trainer.phase == cps::Phase::Running) {
            m_trainer.click(seconds());
            refresh();
        }
    }
    void onNext(CCObject*) { m_trainer.next(); refresh(); }
    void onReset(CCObject*) { m_trainer.stage = 1; m_trainer.reset(); refresh(); }
    void onBack(CCObject*) { CCDirector::sharedDirector()->popScene(); }

public:
    static CPSLabLayer* create() {
        auto self = new CPSLabLayer();
        if (self && self->init()) { self->autorelease(); return self; }
        delete self; return nullptr;
    }
    bool init() {
        if (!CCLayerColor::initWithColor({17, 26, 42, 255})) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto w = size.width, h = size.height;
        label("CPS LAB", w*.5f, h*.88f, .9f)->setColor({100,220,255});
        m_goal = label("", w*.5f, h*.73f, .48f);
        m_info = label("", w*.5f, h*.61f, .36f);
        m_status = label("", w*.5f, h*.48f, .38f);
        m_best = label("", w*.5f, h*.14f, .36f);
        auto menu = CCMenu::create();
        menu->setPosition({0,0});
        addChild(menu);
        m_startButton = button(menu, "COMMENCER", w*.5f, h*.32f, .95f,
            menu_selector(CPSLabLayer::onStart));
        m_target = button(menu, "CLIQUE ICI", w*.5f, h*.32f, 1.4f,
            menu_selector(CPSLabLayer::onClick));
        m_next = button(menu, "SUIVANT", w*.5f, h*.32f, .95f,
            menu_selector(CPSLabLayer::onNext));
        m_reset = button(menu, "RESET", w*.87f, h*.08f, .60f,
            menu_selector(CPSLabLayer::onReset));
        button(menu, "RETOUR", w*.13f, h*.08f, .60f, menu_selector(CPSLabLayer::onBack));
        refresh();
        schedule(schedule_selector(CPSLabLayer::tick));
        return true;
    }
};

class $modify(CPSLabMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({0,0});
        auto sprite = ButtonSprite::create("CPS LAB");
        sprite->setScale(.65f);
        auto item = CCMenuItemSpriteExtra::create(sprite, this,
            menu_selector(CPSLabMenu::onCPSLab));
        item->setPosition({size.width * .5f, size.height * .15f});
        menu->addChild(item);
        this->addChild(menu, 10);
        return true;
    }
    void onCPSLab(CCObject*) {
        if (auto layer = CPSLabLayer::create()) {
            auto scene = CCScene::create();
            scene->addChild(layer);
            CCDirector::sharedDirector()->pushScene(scene);
        }
    }
};
