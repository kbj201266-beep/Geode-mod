#include "StyleLibrary.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace aimd {

namespace {

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

uint8_t toByte(float v) {
    if (!(v > 0.f)) return 0;
    if (v >= 255.f) return 255;
    return static_cast<uint8_t>(v + .5f);
}

// colors: bg, ground, line, object, blockMain, blockDetail, spike, decoA, decoB, pulse
StylePreset makePreset(
    char const* id, char const* name, char const* blurb,
    std::vector<std::string> aliases,
    std::array<char const*, 10> const& colors,
    int rings, int spin, int particles, int pulse, int shift,
    GlowMode glow, bool rainbow = false
) {
    StylePreset preset;
    preset.id = id;
    preset.name = name;
    preset.blurb = blurb;
    preset.aliases = std::move(aliases);

    Plan& plan = preset.plan;
    plan.action = Action::Design;
    plan.styleName = name;
    plan.hasStyle = true;
    Palette& c = plan.colors;
    c.bg = parseHex(colors[0], c.bg);
    c.ground = parseHex(colors[1], c.ground);
    c.line = parseHex(colors[2], c.line);
    c.object = parseHex(colors[3], c.object);
    c.blockMain = parseHex(colors[4], c.blockMain);
    c.blockDetail = parseHex(colors[5], c.blockDetail);
    c.spike = parseHex(colors[6], c.spike);
    c.decoA = parseHex(colors[7], c.decoA);
    c.decoB = parseHex(colors[8], c.decoB);
    c.pulse = parseHex(colors[9], c.pulse);
    plan.levelColors = kColorAll;
    plan.recolor = true;
    plan.rings = rings;
    plan.ringSpin = spin;
    plan.particles = particles;
    plan.beatPulse = pulse;
    plan.colorShift = shift;
    plan.glow = glow;
    plan.rainbow = rainbow;
    return preset;
}

} // namespace

// Aliases are matched in lowercase. A leading '^' marks a short Korean word that
// must stand on its own (so "헬" does not match "헬스").
std::vector<StylePreset> const& stylePresets() {
    static std::vector<StylePreset> const presets = [] {
        std::vector<StylePreset> list;
        list.push_back(makePreset(
            "nine-circles", "Nine Circles", "빨강·검정, 회전하는 원, 강한 비트 펄스",
            {"nine circles", "nine circle", "ninecircles", "nine-circles", "9 circles", "9circles",
             "나인서클", "나인 서클", "나인써클", "나인 써클"},
            {"#0A0000", "#000000", "#FF2020", "#FF3030", "#FF1A1A", "#000000", "#FF2A2A", "#C00000", "#FF5050", "#7A0000"},
            7, 6, 2, 7, 3, GlowMode::On));
        list.push_back(makePreset(
            "bloodbath", "Bloodbath", "진한 핏빛 빨강, 강렬한 펄스",
            {"bloodbath", "blood bath", "블러드배스", "블러드 배스", "블러드바스", "블러드 바스", "블배"},
            {"#140000", "#050000", "#FF0000", "#FF1010", "#FF0000", "#1A0000", "#FF3B3B", "#8B0000", "#FF2020", "#B00000"},
            3, 4, 5, 9, 4, GlowMode::On));
        list.push_back(makePreset(
            "sonic-wave", "Sonic Wave", "파랑·하늘색 네온, 원과 빛",
            {"sonic wave", "sonicwave", "sonic-wave", "소닉웨이브", "소닉 웨이브"},
            {"#000814", "#000000", "#00C8FF", "#00B4FF", "#00AFFF", "#000020", "#7FE7FF", "#0050FF", "#A040FF", "#003C8F"},
            6, 5, 3, 6, 4, GlowMode::On));
        list.push_back(makePreset(
            "cataclysm", "Cataclysm", "독한 초록, 어둡고 거친 분위기",
            {"cataclysm", "카타클리즘", "카타클리슴", "독성", "toxic"},
            {"#001400", "#000000", "#66FF00", "#44FF44", "#33FF33", "#001100", "#CCFF00", "#00A000", "#AAFF00", "#0F5A00"},
            3, 4, 5, 6, 3, GlowMode::On));
        list.push_back(makePreset(
            "acu", "Acu", "보라·청록 네온, 반짝이는 파티클",
            {"acu", "^아쿠"},
            {"#0B0420", "#05010F", "#B266FF", "#9F5FFF", "#9F5FFF", "#0A0A1A", "#45F0FF", "#6A00FF", "#00E5FF", "#3A1A7A"},
            5, 5, 6, 7, 5, GlowMode::On));
        list.push_back(makePreset(
            "tartarus", "Tartarus", "자주·핑크빛 지옥, 묵직한 펄스",
            {"tartarus", "타르타로스", "타타루스"},
            {"#12000F", "#050005", "#C2185B", "#E0115F", "#E0115F", "#12000A", "#FF4D6D", "#6A0DAD", "#FF1744", "#5A0030"},
            6, 5, 4, 8, 4, GlowMode::On));
        list.push_back(makePreset(
            "neon", "Neon", "형광 핑크·민트, 클럽 분위기",
            {"neon", "네온", "형광"},
            {"#050010", "#000000", "#FF00FF", "#00FFCC", "#00FFCC", "#000000", "#FF00AA", "#7A00FF", "#00FFFF", "#40005A"},
            3, 4, 5, 6, 6, GlowMode::On));
        list.push_back(makePreset(
            "hell", "Hell", "용암 주황·빨강, 불꽃 파티클",
            {"hell", "inferno", "lava", "fire", "지옥", "^헬", "용암", "불꽃", "인페르노"},
            {"#1A0500", "#0A0000", "#FF6A00", "#FF4500", "#FF4500", "#200000", "#FFB000", "#FF2000", "#FF8C00", "#6A1500"},
            4, 3, 7, 6, 3, GlowMode::On));
        list.push_back(makePreset(
            "space", "Space", "남보라 우주, 별 파티클",
            {"space", "galaxy", "cosmic", "우주", "스페이스", "은하", "갤럭시"},
            {"#02021A", "#000010", "#8080FF", "#7B68EE", "#7B68EE", "#0A0A2A", "#B0B0FF", "#3A2A8A", "#FFFFFF", "#1A1A5A"},
            2, 1, 9, 2, 2, GlowMode::Off));
        list.push_back(makePreset(
            "ice", "Ice", "하늘색 얼음, 눈송이",
            {"ice", "frozen", "snow", "winter", "얼음", "아이스", "겨울", "눈송이", "빙하"},
            {"#0A2A40", "#08324A", "#E0FFFF", "#BFEFFF", "#BFEFFF", "#1C4E6E", "#FFFFFF", "#7FDBFF", "#FFFFFF", "#2A6A90"},
            2, 2, 7, 3, 2, GlowMode::On));
        list.push_back(makePreset(
            "minimal", "Minimal", "회색·흰색, 장식 최소",
            {"minimal", "simple", "clean", "미니멀", "심플", "깔끔"},
            {"#E6E6E6", "#CFCFCF", "#FFFFFF", "#303030", "#303030", "#F5F5F5", "#303030", "#BDBDBD", "#9E9E9E", "#F5F5F5"},
            0, 0, 0, 2, 0, GlowMode::Off));
        list.push_back(makePreset(
            "rainbow", "Rainbow", "무지개색으로 계속 바뀜",
            {"rainbow", "무지개", "레인보우"},
            {"#100010", "#000000", "#FFFFFF", "#FF0000", "#FF0000", "#000000", "#FFFFFF", "#00FF00", "#00A0FF", "#303030"},
            4, 5, 4, 5, 8, GlowMode::On, true));
        list.push_back(makePreset(
            "retro", "Retro", "옛날 기본 파란 배경",
            {"retro", "classic", "old school", "레트로", "클래식", "옛날"},
            {"#287DFF", "#0066FF", "#FFFFFF", "#FFFFFF", "#FFFFFF", "#000000", "#FFFFFF", "#FFFFFF", "#FFFFFF", "#4F94FF"},
            0, 0, 0, 0, 0, GlowMode::Off));
        list.push_back(makePreset(
            "golden", "Golden", "검정·금색, 고급스러운 빛",
            {"golden", "gold style", "골든"},
            {"#0F0A00", "#000000", "#FFD700", "#FFC400", "#FFC400", "#1A1200", "#FFE680", "#B8860B", "#FFF5CC", "#4A3500"},
            4, 3, 5, 5, 2, GlowMode::On));
        return list;
    }();
    return presets;
}

StylePreset const* findPreset(std::string const& id) {
    for (auto const& preset : stylePresets()) {
        if (preset.id == id) return &preset;
    }
    return nullptr;
}

Rgb parseHex(std::string const& text, Rgb fallback) {
    std::string digits;
    for (char ch : text) {
        if (ch == '#' || ch == ' ') continue;
        if (hexValue(ch) < 0) return fallback;
        digits.push_back(ch);
    }
    if (digits.size() == 3) {
        return Rgb{
            static_cast<uint8_t>(hexValue(digits[0]) * 17),
            static_cast<uint8_t>(hexValue(digits[1]) * 17),
            static_cast<uint8_t>(hexValue(digits[2]) * 17),
        };
    }
    if (digits.size() == 6) {
        auto byteAt = [&](size_t i) {
            return static_cast<uint8_t>(hexValue(digits[i]) * 16 + hexValue(digits[i + 1]));
        };
        return Rgb{byteAt(0), byteAt(2), byteAt(4)};
    }
    return fallback;
}

std::string toHex(Rgb c) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "#%02X%02X%02X",
        static_cast<unsigned>(c.r), static_cast<unsigned>(c.g), static_cast<unsigned>(c.b));
    return buf;
}

Rgb mixColor(Rgb a, Rgb b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    return Rgb{
        toByte(a.r + (b.r - a.r) * t),
        toByte(a.g + (b.g - a.g) * t),
        toByte(a.b + (b.b - a.b) * t),
    };
}

Rgb scaleColor(Rgb c, float f) {
    return Rgb{toByte(c.r * f), toByte(c.g * f), toByte(c.b * f)};
}

float lumaOf(Rgb c) {
    return (0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b) / 255.f;
}

Rgb fromHsv(float h, float s, float v) {
    h = std::fmod(h, 360.f);
    if (h < 0.f) h += 360.f;
    s = std::clamp(s, 0.f, 1.f);
    v = std::clamp(v, 0.f, 1.f);
    float chroma = v * s;
    float x = chroma * (1.f - std::fabs(std::fmod(h / 60.f, 2.f) - 1.f));
    float m = v - chroma;
    float r = 0.f, g = 0.f, b = 0.f;
    if (h < 60.f) { r = chroma; g = x; }
    else if (h < 120.f) { r = x; g = chroma; }
    else if (h < 180.f) { g = chroma; b = x; }
    else if (h < 240.f) { g = x; b = chroma; }
    else if (h < 300.f) { r = x; b = chroma; }
    else { r = chroma; b = x; }
    return Rgb{toByte((r + m) * 255.f), toByte((g + m) * 255.f), toByte((b + m) * 255.f)};
}

void toHsv(Rgb c, float& h, float& s, float& v) {
    float r = c.r / 255.f;
    float g = c.g / 255.f;
    float b = c.b / 255.f;
    float mx = std::max({r, g, b});
    float mn = std::min({r, g, b});
    float d = mx - mn;
    v = mx;
    s = mx <= 0.f ? 0.f : d / mx;
    if (d <= 0.f) {
        h = 0.f;
        return;
    }
    if (mx == r) h = 60.f * std::fmod((g - b) / d, 6.f);
    else if (mx == g) h = 60.f * ((b - r) / d + 2.f);
    else h = 60.f * ((r - g) / d + 4.f);
    if (h < 0.f) h += 360.f;
}

Rgb rotateHue(Rgb c, float deg) {
    float h = 0.f, s = 0.f, v = 0.f;
    toHsv(c, h, s, v);
    return fromHsv(h + deg, s, v);
}

Plan defaultPlan() {
    Plan plan;
    plan.styleName = "Custom";
    return plan;
}

Plan applyPreset(StylePreset const& preset, Plan const& base) {
    Plan plan = preset.plan;
    plan.bpm = base.bpm;
    plan.action = Action::Design;
    plan.hasStyle = true;
    plan.gen = GenMode::None;
    plan.reply = preset.name + " 스타일로 꾸밀게요! (" + preset.blurb + ")";
    return plan;
}

std::string helpText() {
    std::string text =
        "이렇게 말해보세요!\n"
        "- nine circles 스타일처럼 만들어줘\n"
        "- 배경은 검정, 가시는 빨갛게\n"
        "- 원 더 많이, 더 빨리 돌게 해줘\n"
        "- 펄스 빼줘 / 파티클 줄여줘 / 글로우 꺼줘\n"
        "- 웨이브 구간 100칸 어렵게 만들어줘\n"
        "- 되돌려줘 / 장식 지워줘\n"
        "블록을 선택하고 말하면 그 부분만 꾸며요.\n"
        "스타일: ";
    bool first = true;
    for (auto const& preset : stylePresets()) {
        if (!first) text += ", ";
        text += preset.name;
        first = false;
    }
    return text;
}

std::string describePlan(Plan const& plan) {
    std::string text = plan.styleName;
    auto add = [&](char const* label, int value) {
        text += " · ";
        text += label;
        text += " ";
        text += std::to_string(value);
    };
    add("원", plan.rings);
    add("회전", plan.ringSpin);
    add("파티클", plan.particles);
    add("펄스", plan.beatPulse);
    add("색변화", plan.colorShift);
    if (plan.rainbow) text += " · 무지개";
    if (plan.glow == GlowMode::On) text += " · 글로우 켬";
    else if (plan.glow == GlowMode::Off) text += " · 글로우 끔";
    return text;
}

char const* genModeName(GenMode mode) {
    switch (mode) {
        case GenMode::Cube: return "cube";
        case GenMode::Ship: return "ship";
        case GenMode::Wave: return "wave";
        default: return "none";
    }
}

char const* difficultyName(Difficulty difficulty) {
    switch (difficulty) {
        case Difficulty::Easy: return "easy";
        case Difficulty::Hard: return "hard";
        case Difficulty::Extreme: return "extreme";
        default: return "normal";
    }
}

} // namespace aimd
