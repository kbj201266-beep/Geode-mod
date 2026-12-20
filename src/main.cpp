#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

#include "DesignEngine.hpp"
#include "DesignPopup.hpp"

#include <memory>

using namespace geode::prelude;

// Adds the red round "AI" button to the top-right menu of the level editor
// (next to the pause and settings buttons).
class $modify(AIDesignerEditorUI, EditorUI) {
    struct Fields {
        std::shared_ptr<aimd::DesignSession> session;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        this->addDesignerButton();
        return true;
    }

    void addDesignerButton() {
        auto label = CCLabelBMFont::create("AI", "bigFont.fnt");
        label->setScale(.55f);
        auto sprite = CircleButtonSprite::create(label, CircleBaseColor::Red, CircleBaseSize::Small);
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AIDesignerEditorUI::onOpenDesigner)
        );
        button->setID("ai-designer-button"_spr);

        if (auto menu = this->getChildByID("settings-menu")) {
            menu->setContentWidth(menu->getContentWidth() + button->getContentWidth() + 8.f);
            menu->addChild(button);
            menu->updateLayout();
            return;
        }

        // fallback if the menu was not found: our own menu in the same corner
        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("ai-designer-menu"_spr);
        menu->setPosition({winSize.width - 170.f, winSize.height - 22.f});
        menu->addChild(button);
        this->addChild(menu, 100);
    }

    void onOpenDesigner(CCObject*) {
        if (!m_fields->session) {
            m_fields->session = std::make_shared<aimd::DesignSession>(m_editorLayer);
        }
        if (auto popup = DesignPopup::create(m_editorLayer, m_fields->session)) {
            popup->show();
        }
    }
};
