#include "DesignPopup.hpp"

#include "AIClient.hpp"
#include "StyleLibrary.hpp"
#include "TextUtil.hpp"
#include "platform.hpp"

#include <array>

using namespace geode::prelude;

namespace {

constexpr float kWidth = 440.f;
constexpr float kHeight = 290.f;
constexpr float kChatW = 412.f;
constexpr float kChatH = 125.f;
constexpr float kChatY = 120.f;
constexpr size_t kMaxChatLines = 40;

// Quick style buttons (preset ids from StyleLibrary.cpp)
constexpr std::array<char const*, 6> kChipIds = {
    "nine-circles", "sakupen-circles", "slaughterhouse",
    "tidal-wave", "grief", "amethyst",
};

CCMenuItemSpriteExtra* makeButton(
    char const* text, char const* bg, float maxWidth, float maxHeight, CCObject* target, SEL_MenuHandler selector
) {
    auto sprite = ButtonSprite::create(text, "bigFont.fnt", bg, .8f);
    auto size = sprite->getContentSize();
    float scale = 1.f;
    if (size.width > 0.f) scale = std::min<float>(scale, maxWidth / size.width);
    if (size.height > 0.f) scale = std::min<float>(scale, maxHeight / size.height);
    sprite->setScale(scale);
    return CCMenuItemSpriteExtra::create(sprite, target, selector);
}

} // namespace

DesignPopup* DesignPopup::create(LevelEditorLayer* editor, std::shared_ptr<aimd::DesignSession> session) {
    auto ret = new DesignPopup();
    if (ret->init(editor, std::move(session))) {
        ret->autorelease();
        return ret;
    }
    delete ret;
    return nullptr;
}

DesignPopup::~DesignPopup() {
    if (m_alive) *m_alive = false;
}

bool DesignPopup::init(LevelEditorLayer* editor, std::shared_ptr<aimd::DesignSession> session) {
    if (!Popup::init(kWidth, kHeight)) return false;
    m_editor = editor;
    m_session = std::move(session);
    if (!m_session) return false;
    this->setTitle("AI Map Designer");

    auto const size = m_mainLayer->getContentSize();

    // status line (AI or offline)
    m_status = CCLabelBMFont::create("", "chatFont.fnt");
    m_status->setScale(.55f);
    m_status->setColor(ccc3(190, 190, 190));
    m_status->setPosition({size.width / 2.f, 251.f});
    m_mainLayer->addChild(m_status);

    // chat log
    auto box = CCLayerColor::create(ccc4(0, 0, 0, 90), kChatW, kChatH);
    box->setPosition({(size.width - kChatW) / 2.f, kChatY});
    m_mainLayer->addChild(box);
    m_chatNode = CCNode::create();
    m_chatNode->setPosition(box->getPosition());
    m_mainLayer->addChild(m_chatNode);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    // input row: Korean box button (Windows only), English text field, send
    bool nativeInput = aimd::platform::hasNativeTextInput();
    if (nativeInput) {
        auto korLabel = CCLabelTTF::create("한글로 말하기", "Malgun Gothic", 14.f);
        auto korSprite = ButtonSprite::create(korLabel, 110, true, 30.f, "GJ_button_04.png", 1.f);
        auto korSize = korSprite->getContentSize();
        if (korSize.width > 0.f && korSize.height > 0.f) {
            korSprite->setScale(std::min<float>(1.f, std::min<float>(118.f / korSize.width, 28.f / korSize.height)));
        }
        auto korButton = CCMenuItemSpriteExtra::create(korSprite, this, menu_selector(DesignPopup::onKorean));
        korButton->setPosition({72.f, 103.f});
        menu->addChild(korButton);
    }

    m_input = TextInput::create(nativeInput ? 180.f : 300.f, "Type here (English)", "chatFont.fnt");
    m_input->setCommonFilter(CommonFilter::Any);
    m_input->setMaxCharCount(200);
    m_input->setEnterCallback([this](std::string const& value) {
        std::string text = value;
        if (m_input) m_input->setString("");
        this->submit(text);
    });
    m_input->setPosition({nativeInput ? 232.f : 175.f, 103.f});
    m_mainLayer->addChild(m_input);

    auto sendButton = makeButton("Send", "GJ_button_01.png", 70.f, 28.f, this, menu_selector(DesignPopup::onSend));
    sendButton->setPosition({382.f, 103.f});
    menu->addChild(sendButton);

    // quick style buttons: one click, no AI needed
    float const chipX[3] = {82.f, 220.f, 358.f};
    for (size_t i = 0; i < kChipIds.size(); ++i) {
        auto preset = aimd::findPreset(kChipIds[i]);
        if (!preset) continue;
        auto chip = makeButton(
            preset->name.c_str(), "GJ_button_04.png", 128.f, 22.f, this, menu_selector(DesignPopup::onChip)
        );
        chip->setTag(static_cast<int>(i));
        chip->setPosition({chipX[i % 3], i < 3 ? 72.f : 47.f});
        menu->addChild(chip);
    }

    // tools
    struct Tool {
        char const* text;
        char const* bg;
    };
    Tool const tools[6] = {
        {"Wave", "GJ_button_01.png"},
        {"Ship", "GJ_button_01.png"},
        {"Cube", "GJ_button_01.png"},
        {"Undo", "GJ_button_02.png"},
        {"Clear AI", "GJ_button_06.png"},
        {"Help", "GJ_button_05.png"},
    };
    float const toolX[6] = {50.f, 118.f, 186.f, 254.f, 322.f, 390.f};
    for (int i = 0; i < 6; ++i) {
        auto button = makeButton(tools[i].text, tools[i].bg, 62.f, 22.f, this, menu_selector(DesignPopup::onTool));
        button->setTag(i);
        button->setPosition({toolX[i], 20.f});
        menu->addChild(button);
    }

    if (m_session->chat.empty()) {
        std::string greeting =
            "안녕하세요! 원하는 스타일을 말해주세요.\n"
            "예) \"nine circles 스타일처럼 만들어줘\", \"배경 파랗게\", \"원 더 많이\"\n"
            "아래 스타일 버튼을 누르면 바로 적용돼요.";
        if (!aimd::aiEnabled()) {
            greeting += "\n(지금은 오프라인 모드예요. 모드 설정에 Claude API 키를 넣으면 자유롭게 대화할 수 있어요.)";
        }
        addLine(false, greeting);
    }
    refreshStatus();
    refreshChat();
    return true;
}

void DesignPopup::onClose(CCObject* sender) {
    *m_alive = false;
    m_task.cancel();
    Popup::onClose(sender);
}

// ------------------------------------------------------------------ buttons

void DesignPopup::onSend(CCObject*) {
    if (!m_input) return;
    std::string text = m_input->getString();
    m_input->setString("");
    submit(text);
}

void DesignPopup::onKorean(CCObject*) {
    if (m_waiting) {
        Notification::create("AI is still thinking...", NotificationIcon::Warning)->show();
        return;
    }
    auto alive = m_alive;
    // open the native box on the next frame, outside the touch handler
    geode::queueInMainThread([this, alive]() {
        if (!*alive) return;
        std::string text;
        bool ok = aimd::platform::promptText(
            "AI Map Designer",
            "하고 싶은 말을 한국어로 적어주세요.\n"
            "예) nine circles 스타일처럼 만들어줘 / 배경 검정, 가시 빨갛게 / 웨이브 구간 만들어줘",
            text
        );
        if (!ok || !*alive) return;
        this->submit(text);
    });
}

void DesignPopup::onChip(CCObject* sender) {
    int index = static_cast<CCNode*>(sender)->getTag();
    if (index < 0 || index >= static_cast<int>(kChipIds.size())) return;
    auto preset = aimd::findPreset(kChipIds[static_cast<size_t>(index)]);
    if (!preset) return;
    addLine(true, preset->name + " 스타일");
    runPlan(aimd::applyPreset(*preset, m_session->basePlan()));
}

void DesignPopup::onTool(CCObject* sender) {
    int tag = static_cast<CCNode*>(sender)->getTag();
    if (tag == 5) {
        addLine(false, aimd::helpText());
        refreshChat();
        return;
    }
    aimd::Plan plan = m_session->basePlan();
    plan.reply.clear();
    switch (tag) {
        case 0:
        case 1:
        case 2:
            plan.action = aimd::Action::Generate;
            plan.gen = tag == 0 ? aimd::GenMode::Wave : tag == 1 ? aimd::GenMode::Ship : aimd::GenMode::Cube;
            plan.genLength = 80;
            plan.difficulty = aimd::Difficulty::Normal;
            plan.hasStyle = m_session->hasLastPlan();
            addLine(true, tag == 0 ? "웨이브 구간 만들기" : tag == 1 ? "쉽 구간 만들기" : "큐브 구간 만들기");
            break;
        case 3:
            plan.action = aimd::Action::Undo;
            addLine(true, "되돌리기");
            break;
        case 4:
            plan.action = aimd::Action::Clear;
            addLine(true, "AI 장식 지우기");
            break;
        default:
            return;
    }
    runPlan(plan);
}

// ------------------------------------------------------------------ chat flow

void DesignPopup::submit(std::string const& raw) {
    std::string text = aimd::truncateUtf8(aimd::trimText(aimd::sanitizeUtf8(raw)), 600);
    if (text.empty()) return;
    if (m_waiting) {
        Notification::create("AI is still thinking...", NotificationIcon::Warning)->show();
        return;
    }
    addLine(true, text);

    // the AI sees the last few requests (the new one is sent separately)
    auto remember = [this, text]() {
        auto& recent = m_session->recentRequests;
        recent.push_back(text);
        while (recent.size() > 6) recent.erase(recent.begin());
    };

    if (!aimd::aiEnabled()) {
        runOffline(text);
        remember();
        return;
    }

    m_waiting = true;
    refreshStatus();
    refreshChat();
    auto alive = m_alive;
    m_task.spawn(
        aimd::askClaude(text, *m_session),
        [this, alive, text](geode::utils::web::WebResponse response) {
            if (!*alive) return;
            this->onAIResponse(response, text);
        }
    );
    remember();
}

void DesignPopup::onAIResponse(geode::utils::web::WebResponse& response, std::string const& request) {
    m_waiting = false;
    refreshStatus();
    auto result = aimd::parseClaudeResponse(response, m_session->basePlan());
    if (!result.ok) {
        addLine(false, result.error + " 대신 오프라인 모드로 처리할게요.");
        runOffline(request);
        return;
    }
    runPlan(result.plan);
}

void DesignPopup::runOffline(std::string const& request) {
    auto plan = aimd::parseOffline(request, m_session->basePlan(), !m_session->hasLastPlan());
    runPlan(plan);
}

void DesignPopup::runPlan(aimd::Plan const& plan) {
    if (!plan.reply.empty()) addLine(false, plan.reply);
    std::string summary = m_session->apply(plan);
    if (!summary.empty()) addLine(false, summary);
    refreshChat();
}

// ------------------------------------------------------------------ drawing

void DesignPopup::addLine(bool fromUser, std::string const& text) {
    if (text.empty()) return;
    m_session->chat.push_back(aimd::ChatLine{fromUser, text});
    while (m_session->chat.size() > kMaxChatLines) m_session->chat.erase(m_session->chat.begin());
}

void DesignPopup::refreshStatus() {
    if (!m_status) return;
    std::string text;
    if (aimd::aiEnabled()) {
        text = "Claude AI: " + aimd::aiModelName() + (m_waiting ? "  (thinking...)" : "");
    }
    else {
        text = "Offline mode - add a Claude API key in the mod settings for AI chat";
    }
    m_status->setString(text.c_str());
}

// Korean needs a system font, so chat lines are TTF labels (Malgun Gothic), newest at the bottom.
void DesignPopup::refreshChat() {
    if (!m_chatNode) return;
    m_chatNode->removeAllChildrenWithCleanup(true);
    std::vector<aimd::ChatLine> lines = m_session->chat;
    if (m_waiting) lines.push_back(aimd::ChatLine{false, "생각 중..."});

    float y = 4.f;
    float const maxY = kChatH - 4.f;
    for (auto it = lines.rbegin(); it != lines.rend(); ++it) {
        std::string text = std::string(it->fromUser ? "나: " : "AI: ") + aimd::truncateUtf8(it->text, 420);
        auto label = CCLabelTTF::create(
            text.c_str(), "Malgun Gothic", 11.f, CCSize(kChatW - 10.f, 0.f), kCCTextAlignmentLeft
        );
        if (!label) continue;
        label->setAnchorPoint({0.f, 0.f});
        label->setColor(it->fromUser ? ccc3(255, 236, 150) : ccc3(255, 255, 255));
        float h = label->getContentSize().height;
        if (h <= 0.f) continue;
        if (y + h > maxY) {
            if (y > 4.f) break;
            // the newest message alone is taller than the box: shrink it
            float scale = (maxY - y) / h;
            label->setScale(scale);
            h *= scale;
        }
        label->setPosition({5.f, y});
        m_chatNode->addChild(label);
        y += h + 3.f;
    }
}
