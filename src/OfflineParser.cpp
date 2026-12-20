// Offline mode: understands Korean and English keywords without any network access.
#include "StyleLibrary.hpp"
#include "TextUtil.hpp"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace aimd {

namespace {

constexpr size_t kNone = std::string::npos;

using Terms = std::vector<char const*>;

std::string lowerAscii(std::string text) {
    for (auto& ch : text) {
        if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch - 'A' + 'a');
    }
    return text;
}

bool isWordByte(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool isHangulLead(char c) {
    auto u = static_cast<unsigned char>(c);
    return u >= 0xEA && u <= 0xED;
}

// Syllables that may follow a standalone Korean noun: particles and a few suffixes.
constexpr std::string_view kParticles[] = {
    "을", "를", "이", "가", "은", "는", "도", "들", "만", "과", "와", "에",
    "의", "색", "좀", "처", "으", "같", "풍", "느", "랑",
};

bool startsWord(std::string const& text, size_t pos) {
    return !(pos >= 3 && isHangulLead(text[pos - 3]));
}

bool endsNoun(std::string const& text, size_t end) {
    if (end >= text.size() || !isHangulLead(text[end])) return true;
    if (end + 3 > text.size()) return true;
    std::string_view next(text.data() + end, 3);
    for (auto particle : kParticles) {
        if (next == particle) return true;
    }
    return false;
}

struct Match {
    size_t pos = kNone;
    size_t len = 0;
    bool found() const { return pos != kNone; }
};

// Finds `term` in `text`.
// - ASCII terms must be whole words ("red" does not match "bored"); a plural "s" is allowed.
// - '^' prefix: a short Korean noun that must stand on its own ("헬" but not "헬스").
// - '<' prefix: a Korean word that must not continue a previous syllable ("도는" but not "속도는").
Match findTerm(std::string const& text, std::string_view term, size_t from = 0) {
    bool noun = false;
    bool wordStart = false;
    if (!term.empty() && term.front() == '^') {
        noun = true;
        term.remove_prefix(1);
    }
    else if (!term.empty() && term.front() == '<') {
        wordStart = true;
        term.remove_prefix(1);
    }
    if (term.empty()) return {};
    bool ascii = true;
    for (char ch : term) {
        if (static_cast<unsigned char>(ch) >= 0x80) {
            ascii = false;
            break;
        }
    }
    size_t pos = text.find(term, from);
    while (pos != kNone) {
        size_t end = pos + term.size();
        bool ok = true;
        if (ascii) {
            bool leftOk = pos == 0 || !isWordByte(text[pos - 1]);
            bool rightOk = end >= text.size() || !isWordByte(text[end]);
            if (!rightOk && text[end] == 's' && (end + 1 >= text.size() || !isWordByte(text[end + 1]))) {
                rightOk = true;
                end += 1;
            }
            ok = leftOk && rightOk;
        }
        else if (noun) {
            ok = startsWord(text, pos) && endsNoun(text, end);
        }
        else if (wordStart) {
            ok = startsWord(text, pos);
        }
        if (ok) return Match{pos, end - pos};
        pos = text.find(term, pos + 1);
    }
    return {};
}

bool hasAny(std::string const& text, Terms const& terms) {
    for (auto term : terms) {
        if (findTerm(text, term).found()) return true;
    }
    return false;
}

struct Hit {
    size_t pos;
    size_t len;
    int index;
};

// All matches of all entries, sorted by position; overlapping matches keep the longest.
template <class Entry>
std::vector<Hit> collectHits(std::string const& text, std::vector<Entry> const& entries) {
    std::vector<Hit> hits;
    for (size_t i = 0; i < entries.size(); ++i) {
        for (auto term : entries[i].terms) {
            size_t from = 0;
            while (true) {
                Match m = findTerm(text, term, from);
                if (!m.found()) break;
                hits.push_back(Hit{m.pos, m.len, static_cast<int>(i)});
                from = m.pos + 1;
            }
        }
    }
    std::sort(hits.begin(), hits.end(), [](Hit const& a, Hit const& b) {
        if (a.pos != b.pos) return a.pos < b.pos;
        return a.len > b.len;
    });
    std::vector<Hit> out;
    for (auto const& hit : hits) {
        if (!out.empty() && hit.pos < out.back().pos + out.back().len) continue;
        out.push_back(hit);
    }
    return out;
}

// ---------------------------------------------------------------- word lists

struct ColorWord {
    char const* name;
    Rgb color;
    Terms terms;
};

std::vector<ColorWord> const& colorWords() {
    static std::vector<ColorWord> const words = {
        {"빨간색", Rgb{255, 32, 32}, {"빨강", "빨간", "빨갛", "붉은", "붉게", "레드", "red"}},
        {"주황색", Rgb{255, 140, 0}, {"주황", "오렌지", "orange"}},
        {"노란색", Rgb{255, 224, 0}, {"노랑", "노란", "노랗", "옐로", "yellow"}},
        {"초록색", Rgb{32, 224, 64}, {"초록", "녹색", "연두", "green"}},
        {"하늘색", Rgb{0, 229, 255}, {"하늘색", "청록", "민트", "cyan", "aqua", "teal", "mint"}},
        {"파란색", Rgb{32, 96, 255}, {"파랑", "파란", "파랗", "푸른", "푸르", "블루", "blue"}},
        {"남색", Rgb{26, 35, 126}, {"남색", "네이비", "navy"}},
        {"보라색", Rgb{156, 39, 255}, {"보라", "퍼플", "purple", "violet"}},
        {"분홍색", Rgb{255, 79, 200}, {"분홍", "핑크", "pink", "magenta"}},
        {"흰색", Rgb{255, 255, 255}, {"흰", "하얀", "하양", "하얗", "화이트", "white"}},
        {"검은색", Rgb{0, 0, 0}, {"검정", "검은", "검게", "까만", "까맣", "블랙", "black"}},
        {"회색", Rgb{128, 128, 128}, {"회색", "그레이", "gray", "grey"}},
        {"금색", Rgb{255, 196, 0}, {"금색", "황금", "골드", "gold"}},
    };
    return words;
}

// Color words that come before the noun they describe ("빨간 가시", "red spikes").
bool isModifierTerm(std::string_view term) {
    bool ascii = true;
    for (char ch : term) {
        if (static_cast<unsigned char>(ch) >= 0x80) {
            ascii = false;
            break;
        }
    }
    if (ascii) return true;
    for (std::string_view m : {"빨간", "파란", "노란", "하얀", "검은", "까만", "푸른", "붉은", "흰"}) {
        if (term == m) return true;
    }
    return false;
}

enum class Target { BG, Ground, Line, Block, Fill, Spike, Ring, Particle, Pulse };

struct TargetWord {
    Target target;
    char const* name;
    Terms terms;
};

std::vector<TargetWord> const& targetWords() {
    static std::vector<TargetWord> const words = {
        {Target::BG, "배경", {"배경", "background", "bg"}},
        {Target::Ground, "바닥", {"바닥", "^땅", "ground", "floor", "그라운드"}},
        {Target::Line, "라인", {"라인", "line", "선 색", "선색", "^선"}},
        {Target::Block, "블록", {"블록", "블럭", "block", "테두리", "outline"}},
        {Target::Fill, "블록 안쪽", {"안쪽", "채우기", "fill"}},
        {Target::Spike, "가시", {"가시", "스파이크", "spike", "장애물"}},
        {Target::Ring, "원", {"^원", "^링", "서클", "동그라미", "ring", "circle"}},
        {Target::Particle, "파티클", {"파티클", "^별", "입자", "particle", "star"}},
        {Target::Pulse, "펄스", {"펄스", "번쩍", "pulse", "flash"}},
    };
    return words;
}

enum class Feature { Rings, Spin, Particles, Pulse, Shift, Glow };

struct FeatureWord {
    Feature feature;
    char const* name;
    Terms terms;
};

std::vector<FeatureWord> const& featureWords() {
    static std::vector<FeatureWord> const words = {
        {Feature::Rings, "원", {"^원", "원형", "동그라미", "^링", "서클", "ring", "circle"}},
        {Feature::Spin, "회전", {"회전", "돌아", "<도는", "돌게", "빙글", "spin", "spinning", "rotate", "rotation"}},
        {Feature::Particles, "파티클", {"파티클", "^별", "별빛", "입자", "반짝", "눈송이", "particle", "star", "snow", "sparkle"}},
        {Feature::Pulse, "펄스", {"펄스", "비트", "번쩍", "깜빡", "pulse", "beat", "flash"}},
        {Feature::Shift, "색 변화", {"색 변화", "색변화", "색이 바뀌", "색 바뀌", "색깔 변화", "색깔이 바뀌", "색깔 바뀌",
                                     "color shift", "colour shift", "color change"}},
        {Feature::Glow, "글로우", {"글로우", "glow", "빛나", "발광"}},
    };
    return words;
}

Terms const kHelpWords = {"help", "도움말", "사용법", "명령어", "뭐 할 수", "뭘 할 수", "무엇을 할 수", "어떻게 써", "어떻게 사용"};
Terms const kUndoWords = {"undo", "되돌", "실행 취소", "실행취소", "원래대로", "취소해", "취소 해", "ctrl+z"};
Terms const kClearWords = {"clear", "초기화", "장식 지워", "장식 삭제", "장식 없애", "장식 다 지워", "데코 지워", "데코 삭제",
                           "다 지워", "전부 지워", "모두 지워", "싹 지워", "다 없애", "전부 없애", "remove all", "delete all"};
Terms const kHelloWords = {"안녕", "하이", "hello", "hi", "hey", "ㅎㅇ"};
Terms const kThanksWords = {"고마워", "고맙", "감사", "thanks", "thank", "땡큐", "ㄱㅅ"};
Terms const kVagueWords = {"꾸며", "꾸미", "꾸밀", "디자인", "멋지게", "멋있게", "예쁘게", "이쁘게", "화려하게", "아무거나",
                           "design", "decorate", "pretty", "cool", "beautiful", "스타일", "style"};
Terms const kOtherWords = {"바꿔", "다른", "change", "another", "random", "랜덤"};
Terms const kGenIntentWords = {"구간", "만들", "생성", "추가", "넣어", "넣기", "이어", "칸", "블록", "블럭", "레벨", "맵",
                               "길게", "짧게", "어렵게", "쉽게", "section", "part", "make", "generate", "create",
                               "add", "build", "level", "map"};
Terms const kDarkWords = {"어둡", "어두운", "다크", "dark", "darker"};
Terms const kBrightWords = {"밝게", "밝은", "밝아", "환하게", "bright", "brighter", "lighter"};

Terms const kKeepWords = {"그대로", "유지", "keep"};
Terms const kOffWords = {"없애", "없이", "없게", "없는", "없도록", "빼", "끄", "꺼", "제거", "지워", "삭제", "그만", "멈춰",
                         "멈추", "정지", "^안", "off", "remove", "without", "disable", "no", "stop", "none"};
Terms const kDownWords = {"덜", "적게", "줄여", "줄이", "약하게", "조금만", "살짝", "less", "fewer", "weaker", "reduce", "lower"};
Terms const kUpWords = {"더", "많이", "많게", "늘려", "늘리", "강하게", "세게", "엄청", "추가", "more", "stronger", "lots",
                        "increase", "add"};
Terms const kFastWords = {"빠르게", "빨리", "빠른", "faster", "fast", "quick", "quickly"};
Terms const kSlowWords = {"느리게", "천천히", "느린", "slower", "slow", "slowly"};

// ---------------------------------------------------------------- helpers

enum class Dir { Set, Up, Down, Off, Keep };

Dir directionIn(std::string const& text, size_t from, size_t to) {
    if (from >= to || from >= text.size()) return Dir::Set;
    std::string part = text.substr(from, to - from);
    if (hasAny(part, kKeepWords)) return Dir::Keep;
    if (hasAny(part, kOffWords)) return Dir::Off;
    if (hasAny(part, kDownWords)) return Dir::Down;
    if (hasAny(part, kUpWords)) return Dir::Up;
    return Dir::Set;
}

int adjust(int value, Dir dir) {
    switch (dir) {
        case Dir::Off: return 0;
        case Dir::Down: return value > 0 ? std::max(1, value - 3) : 0;
        case Dir::Up: return value == 0 ? 6 : std::min(10, value + 3);
        case Dir::Keep: return value;
        default: return value == 0 ? 5 : value;
    }
}

// Blanks out speed words (and a "더"/"덜" right before them) so that
// "원 더 빨리 돌게" changes the spin speed, not the number of rings.
std::string stripSpeedWords(std::string text) {
    for (Terms const* list : {&kFastWords, &kSlowWords}) {
        for (auto term : *list) {
            while (true) {
                Match m = findTerm(text, term);
                if (!m.found()) break;
                size_t start = m.pos;
                size_t p = start;
                while (p > 0 && text[p - 1] == ' ') --p;
                if (p >= 3 && (text.compare(p - 3, 3, "더") == 0 || text.compare(p - 3, 3, "덜") == 0)) start = p - 3;
                size_t end = m.pos + m.len;
                text.replace(start, end - start, std::string(end - start, ' '));
            }
        }
    }
    return text;
}

int readNumberBefore(std::string const& text, size_t pos) {
    size_t end = pos;
    while (end > 0 && text[end - 1] == ' ') --end;
    size_t start = end;
    while (start > 0 && text[start - 1] >= '0' && text[start - 1] <= '9') --start;
    if (start == end || end - start > 5) return 0;
    return std::atoi(text.substr(start, end - start).c_str());
}

int readNumberAfter(std::string const& text, size_t pos) {
    size_t i = pos;
    while (i < text.size() && (text[i] == ' ' || text[i] == ':' || text[i] == '=')) ++i;
    size_t start = i;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9' && i - start < 5) ++i;
    if (i == start) return 0;
    return std::atoi(text.substr(start, i - start).c_str());
}

int parseBpm(std::string const& text) {
    for (std::string_view word : {std::string_view("bpm"), std::string_view("템포"), std::string_view("tempo")}) {
        size_t pos = text.find(word);
        if (pos == kNone) continue;
        int value = readNumberAfter(text, pos + word.size());
        if (value == 0) value = readNumberBefore(text, pos);
        if (value >= 40 && value <= 400) return value;
    }
    return 0;
}

int parseLength(std::string const& text) {
    for (char const* unit : {"칸", "블록", "블럭", "block", "column"}) {
        size_t pos = text.find(unit);
        while (pos != kNone) {
            int value = readNumberBefore(text, pos);
            if (value > 0) return value;
            pos = text.find(unit, pos + 1);
        }
    }
    if (hasAny(text, {"길게", "길고", "long"})) return 140;
    if (hasAny(text, {"짧게", "짧고", "짧은", "short"})) return 45;
    return 0;
}

GenMode detectGen(std::string const& text) {
    if (hasAny(text, {"wave", "웨이브"})) return GenMode::Wave;
    if (hasAny(text, {"ship", "비행선", "비행기"})) return GenMode::Ship;
    // "쉽" alone means ship, but "쉽게 / 쉽다 / 쉽지 ..." means "easy".
    size_t pos = text.find("쉽");
    while (pos != kNone) {
        size_t end = pos + 3;
        bool easyWord = false;
        if (end + 3 <= text.size()) {
            std::string_view next(text.data() + end, 3);
            for (std::string_view s : {"게", "다", "지", "고", "네", "습", "니", "죠", "잖"}) {
                if (next == s) easyWord = true;
            }
        }
        if (!easyWord) return GenMode::Ship;
        pos = text.find("쉽", end);
    }
    if (hasAny(text, {"cube", "큐브"})) return GenMode::Cube;
    return GenMode::None;
}

Difficulty detectDifficulty(std::string const& text, Difficulty fallback) {
    if (hasAny(text, {"극악", "extreme", "익스트림", "불가능", "demon", "데몬"})) return Difficulty::Extreme;
    if (hasAny(text, {"어렵", "어려운", "hard", "하드", "고수"})) return Difficulty::Hard;
    if (hasAny(text, {"쉽게", "쉬운", "쉽다", "easy", "초보"})) return Difficulty::Easy;
    if (hasAny(text, {"보통", "normal", "노멀"})) return Difficulty::Normal;
    return fallback;
}

char const* genModeKorean(GenMode mode) {
    switch (mode) {
        case GenMode::Cube: return "큐브";
        case GenMode::Ship: return "쉽";
        case GenMode::Wave: return "웨이브";
        default: return "";
    }
}

char const* difficultyKorean(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "쉬움";
        case Difficulty::Hard: return "어려움";
        case Difficulty::Extreme: return "극악";
        default: return "보통";
    }
}

void applyAccent(Plan& plan, Rgb color) {
    auto& c = plan.colors;
    Rgb const white{255, 255, 255};
    if (color.r == 0 && color.g == 0 && color.b == 0) {
        c.bg = color;
        c.ground = color;
        plan.levelColors |= kColorBG | kColorGround;
        return;
    }
    c.blockMain = color;
    c.object = color;
    c.line = color;
    c.spike = mixColor(color, white, .35f);
    c.decoA = scaleColor(color, .75f);
    c.decoB = mixColor(color, white, .4f);
    c.pulse = scaleColor(color, .45f);
    plan.levelColors |= kColorLine | kColorObject;
    plan.recolor = true;
    // keep bright blocks readable on a bright background
    if (lumaOf(color) > .7f && lumaOf(c.bg) > .6f) {
        c.bg = scaleColor(c.bg, .15f);
        c.ground = scaleColor(c.ground, .15f);
        plan.levelColors |= kColorBG | kColorGround;
    }
}

void applyTarget(Plan& plan, Target target, Rgb color) {
    auto& c = plan.colors;
    switch (target) {
        case Target::BG:
            c.bg = color;
            plan.levelColors |= kColorBG;
            break;
        case Target::Ground:
            c.ground = color;
            plan.levelColors |= kColorGround;
            break;
        case Target::Line:
            c.line = color;
            plan.levelColors |= kColorLine;
            break;
        case Target::Block:
            c.blockMain = color;
            c.object = color;
            plan.recolor = true;
            plan.levelColors |= kColorObject;
            break;
        case Target::Fill:
            c.blockDetail = color;
            plan.recolor = true;
            break;
        case Target::Spike:
            c.spike = color;
            plan.recolor = true;
            break;
        case Target::Ring:
            c.decoA = color;
            if (plan.rings == 0) {
                plan.rings = 5;
                plan.ringSpin = std::max(plan.ringSpin, 4);
            }
            break;
        case Target::Particle:
            c.decoB = color;
            if (plan.particles == 0) plan.particles = 5;
            break;
        case Target::Pulse:
            c.pulse = color;
            if (plan.beatPulse == 0) plan.beatPulse = 5;
            break;
    }
}

std::string joinNotes(std::vector<std::string> const& notes) {
    std::string out;
    for (size_t i = 0; i < notes.size(); ++i) {
        if (i > 0) out += ", ";
        out += notes[i];
    }
    return out;
}

} // namespace

Plan parseOffline(std::string const& rawText, Plan const& base, bool fresh) {
    std::string text = lowerAscii(trimText(rawText));
    Plan plan = base;
    plan.reply.clear();
    plan.action = Action::Chat;
    plan.gen = GenMode::None;

    if (text.empty()) {
        plan.reply = "무엇을 할지 말해주세요! 예: nine circles 스타일처럼 만들어줘";
        return plan;
    }
    if (hasAny(text, kHelpWords)) {
        plan.reply = helpText();
        return plan;
    }
    if (hasAny(text, kUndoWords)) {
        plan.action = Action::Undo;
        plan.reply = "마지막 작업을 되돌릴게요.";
        return plan;
    }

    // ---- style name ("X 말고 Y" / "X 대신 Y" means Y)
    bool preferLast = hasAny(text, {"말고", "대신", "아니라", "아니고"});
    StylePreset const* style = nullptr;
    size_t stylePos = kNone;
    for (auto const& preset : stylePresets()) {
        for (auto const& alias : preset.aliases) {
            size_t from = 0;
            while (true) {
                Match m = findTerm(text, alias, from);
                if (!m.found()) break;
                bool better = style == nullptr || (preferLast ? m.pos > stylePos : m.pos < stylePos);
                if (better) {
                    style = &preset;
                    stylePos = m.pos;
                }
                from = m.pos + 1;
            }
        }
    }
    // Blank out style names so words inside them ("sonic WAVE", "nine CIRCLES") are not read as commands.
    std::string work = text;
    for (auto const& preset : stylePresets()) {
        for (auto const& alias : preset.aliases) {
            while (true) {
                Match m = findTerm(work, alias);
                if (!m.found()) break;
                work.replace(m.pos, m.len, std::string(m.len, ' '));
            }
        }
    }

    std::vector<std::string> notes;
    bool designChanged = false;
    if (style) {
        plan = applyPreset(*style, base);
        designChanged = true;
    }

    // ---- colors, attached to the nearest target word
    auto const& colors = colorWords();
    auto const& targets = targetWords();
    auto colorHits = collectHits(work, colors);
    auto targetHits = collectHits(work, targets);
    for (auto const& hit : colorHits) {
        auto const& word = colors[static_cast<size_t>(hit.index)];
        bool modifier = isModifierTerm(std::string_view(work).substr(hit.pos, hit.len));
        int best = -1;
        size_t bestDist = 25;
        for (size_t t = 0; t < targetHits.size(); ++t) {
            auto const& target = targetHits[t];
            size_t dist = 0;
            if (target.pos + target.len <= hit.pos) {
                dist = hit.pos - (target.pos + target.len) + (modifier ? 4 : 0);
            }
            else if (target.pos >= hit.pos + hit.len) {
                dist = target.pos - (hit.pos + hit.len) + (modifier ? 0 : 4);
            }
            else {
                continue;
            }
            if (dist < bestDist) {
                bestDist = dist;
                best = static_cast<int>(t);
            }
        }
        if (best >= 0) {
            auto const& target = targets[static_cast<size_t>(targetHits[static_cast<size_t>(best)].index)];
            applyTarget(plan, target.target, word.color);
            notes.push_back(std::string(target.name) + " " + word.name);
        }
        else {
            applyAccent(plan, word.color);
            notes.push_back(std::string("포인트 색 ") + word.name);
        }
        designChanged = true;
    }

    // ---- feature intensities
    auto const& features = featureWords();
    auto featureHits = collectHits(work, features);
    bool ringsMentioned = false;
    for (auto const& hit : featureHits) {
        auto f = features[static_cast<size_t>(hit.index)].feature;
        if (f == Feature::Rings || f == Feature::Spin) ringsMentioned = true;
    }
    bool spinHandled = false;
    bool fast = hasAny(work, kFastWords);
    bool slow = hasAny(work, kSlowWords);
    if ((fast || slow) && ringsMentioned) {
        plan.ringSpin = adjust(plan.ringSpin, slow ? Dir::Down : Dir::Up);
        if (plan.rings == 0) plan.rings = 5;
        notes.push_back("회전 " + std::to_string(plan.ringSpin));
        designChanged = true;
        spinHandled = true;
    }
    std::string dirText = stripSpeedWords(work);
    bool handled[6] = {false, false, false, false, false, false};
    for (size_t i = 0; i < featureHits.size(); ++i) {
        auto const& hit = featureHits[i];
        auto const& word = features[static_cast<size_t>(hit.index)];
        auto slot = static_cast<size_t>(word.feature);
        if (handled[slot]) continue;
        if (word.feature == Feature::Spin && spinHandled) continue;
        handled[slot] = true;

        size_t afterEnd = i + 1 < featureHits.size() ? featureHits[i + 1].pos : dirText.size();
        size_t beforeStart = i > 0 ? featureHits[i - 1].pos + featureHits[i - 1].len : 0;
        bool asciiTerm = static_cast<unsigned char>(work[hit.pos]) < 0x80;
        Dir dir = Dir::Set;
        if (asciiTerm) {
            // English: "more rings", "remove the pulses"
            dir = directionIn(dirText, beforeStart, hit.pos);
            if (dir == Dir::Set) dir = directionIn(dirText, hit.pos + hit.len, afterEnd);
        }
        else {
            // Korean: "원 더 많이", "펄스 빼줘"
            dir = directionIn(dirText, hit.pos + hit.len, afterEnd);
            if (dir == Dir::Set) dir = directionIn(dirText, beforeStart, hit.pos);
        }
        if (dir == Dir::Keep) continue;

        if (word.feature == Feature::Glow) {
            plan.glow = (dir == Dir::Off || dir == Dir::Down) ? GlowMode::Off : GlowMode::On;
            notes.push_back(plan.glow == GlowMode::On ? "글로우 켬" : "글로우 끔");
            designChanged = true;
            continue;
        }
        int* value = nullptr;
        switch (word.feature) {
            case Feature::Rings: value = &plan.rings; break;
            case Feature::Spin: value = &plan.ringSpin; break;
            case Feature::Particles: value = &plan.particles; break;
            case Feature::Pulse: value = &plan.beatPulse; break;
            case Feature::Shift: value = &plan.colorShift; break;
            default: break;
        }
        if (!value) continue;
        *value = adjust(*value, dir);
        notes.push_back(std::string(word.name) + " " + (*value == 0 ? std::string("끔") : std::to_string(*value)));
        designChanged = true;
    }
    if (plan.ringSpin > 0 && plan.rings == 0 && handled[static_cast<size_t>(Feature::Spin)]) plan.rings = 5;

    // ---- brightness
    if (hasAny(work, kDarkWords)) {
        plan.colors.bg = scaleColor(plan.colors.bg, .5f);
        plan.colors.ground = scaleColor(plan.colors.ground, .5f);
        plan.colors.blockDetail = scaleColor(plan.colors.blockDetail, .6f);
        plan.levelColors |= kColorBG | kColorGround;
        notes.push_back("더 어둡게");
        designChanged = true;
    }
    else if (hasAny(work, kBrightWords)) {
        Rgb const white{255, 255, 255};
        plan.colors.bg = mixColor(plan.colors.bg, white, .2f);
        plan.colors.ground = mixColor(plan.colors.ground, white, .2f);
        plan.levelColors |= kColorBG | kColorGround;
        notes.push_back("더 밝게");
        designChanged = true;
    }

    // ---- music
    int bpm = parseBpm(work);
    if (bpm > 0) {
        plan.bpm = bpm;
        notes.push_back("BPM " + std::to_string(bpm));
        designChanged = true;
    }

    // ---- gameplay generation
    GenMode gen = detectGen(work);
    bool genIntent = hasAny(work, kGenIntentWords);

    // ---- vague "make it pretty": reuse the current style, or pick one
    if (!designChanged && gen == GenMode::None && hasAny(work, kVagueWords)) {
        auto const& presets = stylePresets();
        int current = -1;
        for (size_t i = 0; i < presets.size(); ++i) {
            if (presets[i].name == base.styleName) current = static_cast<int>(i);
        }
        StylePreset const* pick = nullptr;
        if (hasAny(work, kOtherWords) || current < 0) {
            if (current >= 0 && presets.size() > 1) {
                size_t offset = 1 + text.size() % (presets.size() - 1);
                pick = &presets[(static_cast<size_t>(current) + offset) % presets.size()];
            }
            else {
                pick = findPreset("nine-circles");
            }
        }
        else {
            pick = &presets[static_cast<size_t>(current)];
        }
        if (pick) {
            plan = applyPreset(*pick, base);
            style = pick;
            designChanged = true;
        }
    }

    if (!designChanged && gen == GenMode::None) {
        if (hasAny(work, kClearWords)) {
            plan.action = Action::Clear;
            plan.reply = "AI가 만든 장식을 지울게요.";
            return plan;
        }
        if (hasAny(work, kThanksWords)) {
            plan.reply = "천만에요! 또 바꾸고 싶은 게 있으면 말해주세요.";
            return plan;
        }
        if (hasAny(work, kHelloWords)) {
            plan.reply = "안녕하세요! 어떤 스타일로 꾸며볼까요? 예: nine circles 스타일처럼 만들어줘";
            return plan;
        }
        plan.reply =
            "음... 잘 이해하지 못했어요. 이렇게 말해보세요: \"nine circles 스타일처럼 만들어줘\", "
            "\"배경 파랗게\", \"원 더 많이\", \"웨이브 구간 만들어줘\". (Help 버튼에 예시가 더 있어요)";
        return plan;
    }

    if (gen != GenMode::None && (genIntent || !designChanged)) {
        plan.action = Action::Generate;
        plan.gen = gen;
        int length = parseLength(work);
        plan.genLength = length > 0 ? std::clamp(length, 20, 300) : 80;
        plan.difficulty = detectDifficulty(work, Difficulty::Normal);
        plan.hasStyle = designChanged || !fresh;
        notes.insert(notes.begin(),
            std::string(genModeKorean(gen)) + " 구간 " + std::to_string(plan.genLength) + "칸 (" +
            difficultyKorean(plan.difficulty) + ")");
    }
    else {
        plan.action = Action::Design;
        plan.hasStyle = true;
        if (!style && plan.styleName.empty()) plan.styleName = "Custom";
    }

    std::string prefix;
    if (style) prefix = style->name + " 스타일로 꾸밀게요! (" + style->blurb + ")";
    else if (plan.action == Action::Generate) prefix = "새 구간을 만들게요!";
    else prefix = "알겠어요!";
    std::string details = joinNotes(notes);
    plan.reply = details.empty() ? prefix : prefix + " [" + details + "]";
    return plan;
}

} // namespace aimd
