#pragma once

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>

#include "DesignEngine.hpp"

#include <memory>
#include <string>
#include <vector>

// The chat window opened by the red "AI" button in the editor. English only, drawn with the game's bitmap font.
class DesignPopup : public geode::Popup {
public:
    static DesignPopup* create(LevelEditorLayer* editor, std::shared_ptr<aimd::DesignSession> session);
    void onClose(cocos2d::CCObject* sender) override;
    ~DesignPopup() override;

protected:
    bool init(LevelEditorLayer* editor, std::shared_ptr<aimd::DesignSession> session);

private:
    struct WrappedLine {
        std::string text;
        bool fromUser;
        bool firstOfMessage;
    };

    LevelEditorLayer* m_editor = nullptr;
    std::shared_ptr<aimd::DesignSession> m_session;
    geode::TextInput* m_input = nullptr;
    cocos2d::CCNode* m_chatNode = nullptr;
    cocos2d::CCLabelBMFont* m_status = nullptr;
    cocos2d::CCLabelBMFont* m_measure = nullptr;
    CCMenuItemSpriteExtra* m_upButton = nullptr;
    CCMenuItemSpriteExtra* m_downButton = nullptr;
    geode::async::TaskHolder<geode::utils::web::WebResponse> m_task;
    std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);
    bool m_waiting = false;
    int m_scroll = 0;  // lines scrolled up from the newest

    void onSend(cocos2d::CCObject* sender);
    void onChip(cocos2d::CCObject* sender);
    void onTool(cocos2d::CCObject* sender);
    void onScroll(cocos2d::CCObject* sender);

    void submit(std::string const& raw);
    void onAIResponse(geode::utils::web::WebResponse& response, std::string const& request);
    void runOffline(std::string const& request);
    void runPlan(aimd::Plan const& plan);
    void addLine(bool fromUser, std::string const& text);
    void refreshChat();
    void refreshStatus();
    std::vector<std::string> wrapText(std::string const& text, float maxWidth);
    float textWidth(std::string const& text);
    float lineHeight();
};
