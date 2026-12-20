#include "DesignPopup.hpp"

#include "AIClient.hpp"
#include "StyleLibrary.hpp"
#include "TextUtil.hpp"

#include <algorithm>
#include <array>
#include <iterator>

using namespace geode::prelude;

namespace {

constexpr float kWidth = 440.f;
constexpr float kHeight = 300.f;
constexpr float kChatW = 412.f;
constexpr float kChatH = 122.f;
constexpr float kChatY = 126.f;
constexpr float kTextPad = 6.f;
constexpr float kTextW = kChatW - kTextPad - 26.f;  // room for the scroll arrows on the right
constexpr float kTextScale = .5f;
constexpr size_t kMaxChatLines = 40;
char const* const kFont = "chatFont.fnt";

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

CCMenuItemSpriteExtra* makeArrow(bool up, CCObject* target, SEL_MenuHandler selector) {
    CCNode* sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
    if (sprite) {
        sprite->setScale(.4f);
        sprite->setRotation(up ? 90.f : -90.f);  // the arrow points left
    }
    else {
        auto fallback = ButtonSprite::create(up ? "Up" : "Dn", "bigFont.fnt", "GJ_button_04.png", .5f);
        fallback->setScale(.5f);
        sprite = fallback;
    }
    auto item = CCMenuItemSpriteExtra::create(sprite, target, selector);
    item->setTag(up ? 1 : -1);
    return item;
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

    // hidden label used to measure text for word wrapping
    m_measure = CCLabelBMFont::create("", kFont);
    m_measure->setVisible(false);
    m_mainLayer->addChild(m_measure);

    // status line (AI or offline)
    m_status = CCLabelBMFont::create("", kFont);
    m_status->setColor(ccc3(180, 190, 205));
    m_status->setPosition({size.width / 2.f, kChatY + kChatH + 11.f});
    m_mainLayer->addChild(m_status);

    // chat log
    float boxX = (size.width - kChatW) / 2.f;
    auto box = CCLayerColor::create(ccc4(0, 0, 0, 110), kChatW, kChatH);
    box->setPosition({boxX, kChatY});
    m_mainLayer->addChild(box);
    m_chatNode = CCNode::create();
    m_chatNode->setPosition({boxX, kChatY});
    m_mainLayer->addChild(m_chatNode);

    auto menu = CCMenu::create();
    menu->setPosition({0.f, 0.f});
    m_mainLayer->addChild(menu);

    m_upButton = makeArrow(true, this, menu_selector(DesignPopup::onScroll));
    m_upButton->setPosition({boxX + kChatW - 12.f, kChatY + kChatH - 14.f});
    menu->addChild(m_upButton);
    m_downButton = makeArrow(false, this, menu_selector(DesignPopup::onScroll));
    m_downButton->setPosition({boxX + kChatW - 12.f, kChatY + 14.f});
    menu->addChild(m_downButton);

    // input row: text field and send
    m_input = TextInput::create(330.f, "Type here, e.g. make it like amethyst", kFont);
    m_input->setCommonFilter(CommonFilter::Any);
    m_input->setMaxCharCount(200);
    m_input->setEnterCallback([this](std::string const& value) {
        std::string text = value;
        if (m_input) m_input->setString("");
        this->submit(text);
    });
    m_input->setPosition({boxX + 165.f, 106.f});
    m_mainLayer->addChild(m_input);

    auto sendButton = makeButton("Send", "GJ_button_01.png", 64.f, 28.f, this, menu_selector(DesignPopup::onSend));
    sendButton->setPosition({boxX + kChatW - 34.f, 106.f});
    menu->addChild(sendButton);

    // quick style buttons: one click, no AI needed (2 rows of 3)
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
        button->setPosition({toolX[i], 18.f});
        menu->addChild(button);
    }

    if (m_session->chat.empty()) {
        std::string greeting =
            "Hi! I'm your level designer. Tap a style below, or type anything, like:\n"
            "- make it like amethyst\n"
            "- stronger colors, more crystals\n"
            "- pink circles and a black background\n"
            "- add a hard wave part";
        if (!aimd::aiEnabled()) {
            greeting += "\n(Offline mode. Add a Claude API key in the mod settings for smarter chat.)";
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

void DesignPopup::onChip(CCObject* sender) {
    int index = static_cast<CCNode*>(sender)->getTag();
    if (index < 0 || index >= static_cast<int>(kChipIds.size())) return;
    auto preset = aimd::findPreset(kChipIds[static_cast<size_t>(index)]);
    if (!preset) return;
    addLine(true, "Make it like " + preset->name);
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
            addLine(true, tag == 0 ? "Add a wave part" : tag == 1 ? "Add a ship part" : "Add a cube part");
            break;
        case 3:
            plan.action = aimd::Action::Undo;
            addLine(true, "Undo");
            break;
        case 4:
            plan.action = aimd::Action::Clear;
            addLine(true, "Clear the AI decoration");
            break;
        default:
            return;
    }
    runPlan(plan);
}

void DesignPopup::onScroll(CCObject* sender) {
    int dir = static_cast<CCNode*>(sender)->getTag();
    m_scroll = std::max<int>(0, m_scroll + dir * 3);
    refreshChat();
}

// ------------------------------------------------------------------ chat flow

void DesignPopup::submit(std::string const& raw) {
    std::string cleaned = aimd::trimText(aimd::sanitizeUtf8(raw));
    std::string text = aimd::truncateUtf8(aimd::trimText(aimd::asciiOnly(cleaned)), 300);
    if (cleaned.empty()) return;
    if (m_waiting) {
        Notification::create("AI is still thinking...", NotificationIcon::Warning)->show();
        return;
    }
    if (text.empty()) {
        addLine(false, "Please type in English. The game font can only show English letters.");
        refreshChat();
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
        addLine(false, result.error + " Using offline mode instead.");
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
    std::string clean = aimd::asciiOnly(text);
    if (aimd::trimText(clean).empty()) return;
    m_session->chat.push_back(aimd::ChatLine{fromUser, clean});
    while (m_session->chat.size() > kMaxChatLines) m_session->chat.erase(m_session->chat.begin());
    m_scroll = 0;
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
    m_status->setScale(1.f);
    float width = m_status->getContentSize().width;
    float scale = .5f;
    if (width > 0.f) scale = std::min<float>(scale, kChatW / width);
    m_status->setScale(scale);
}

float DesignPopup::textWidth(std::string const& text) {
    if (!m_measure || text.empty()) return 0.f;
    m_measure->setString(text.c_str());
    return m_measure->getContentSize().width * kTextScale;
}

float DesignPopup::lineHeight() {
    if (!m_measure) return 14.f;
    m_measure->setString("Ag");
    return std::max<float>(8.f, m_measure->getContentSize().height * kTextScale);
}

// Greedy word wrap measured with the real font, so lines never run past the box.
std::vector<std::string> DesignPopup::wrapText(std::string const& text, float maxWidth) {
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= text.size()) {
        size_t nl = text.find('\n', start);
        std::string paragraph = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        std::string line;
        size_t i = 0;
        while (i < paragraph.size()) {
            while (i < paragraph.size() && paragraph[i] == ' ') ++i;
            if (i >= paragraph.size()) break;
            size_t end = paragraph.find(' ', i);
            if (end == std::string::npos) end = paragraph.size();
            std::string word = paragraph.substr(i, end - i);
            i = end;
            std::string candidate = line.empty() ? word : line + " " + word;
            if (textWidth(candidate) <= maxWidth) {
                line = candidate;
                continue;
            }
            if (!line.empty()) lines.push_back(line);
            line.clear();
            // a single word wider than the box is cut into pieces
            while (word.size() > 1 && textWidth(word) > maxWidth) {
                size_t k = word.size() - 1;
                while (k > 1 && textWidth(word.substr(0, k)) > maxWidth) --k;
                lines.push_back(word.substr(0, k));
                word = word.substr(k);
            }
            line = word;
        }
        lines.push_back(line);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    while (!lines.empty() && aimd::trimText(lines.back()).empty()) lines.pop_back();
    if (lines.empty()) lines.push_back("");
    return lines;
}

// Newest message at the bottom. Every line is its own label placed one line height apart, so nothing overlaps.
void DesignPopup::refreshChat() {
    if (!m_chatNode) return;
    m_chatNode->removeAllChildrenWithCleanup(true);
    std::vector<aimd::ChatLine> messages = m_session->chat;
    if (m_waiting) messages.push_back(aimd::ChatLine{false, "thinking..."});

    float const lineH = lineHeight();
    float const top = kChatH - 5.f;
    int const visible = std::max<int>(1, static_cast<int>((top - 5.f) / lineH));

    // wrap from the newest message back, only as far as needed
    std::vector<WrappedLine> lines;  // newest first
    bool reachedOldest = true;
    for (auto it = messages.rbegin(); it != messages.rend(); ++it) {
        std::string text = std::string(it->fromUser ? "You: " : "AI: ") + it->text;
        auto wrapped = wrapText(text, kTextW);
        for (size_t k = wrapped.size(); k-- > 0;) {
            lines.push_back(WrappedLine{wrapped[k], it->fromUser, k == 0});
        }
        if (static_cast<int>(lines.size()) > visible + m_scroll + 2) {
            reachedOldest = std::next(it) == messages.rend();
            break;
        }
    }
    int const total = static_cast<int>(lines.size());
    if (reachedOldest) m_scroll = std::clamp<int>(m_scroll, 0, std::max<int>(0, total - visible));

    float y = 5.f;
    int shown = m_scroll;
    for (int i = m_scroll; i < total; ++i) {
        if (y + lineH > top) break;
        auto const& line = lines[static_cast<size_t>(i)];
        auto label = CCLabelBMFont::create(line.text.c_str(), kFont);
        if (!label) continue;
        label->setScale(kTextScale);
        label->setAnchorPoint({0.f, 0.f});
        label->setColor(line.fromUser ? ccc3(255, 220, 110) : ccc3(235, 245, 255));
        label->setPosition({kTextPad, y});
        m_chatNode->addChild(label);
        y += lineH;
        if (line.firstOfMessage) y += 3.f;  // small gap between messages
        shown = i + 1;
    }
    if (m_upButton) m_upButton->setVisible(shown < total || !reachedOldest);
    if (m_downButton) m_downButton->setVisible(m_scroll > 0);
}
