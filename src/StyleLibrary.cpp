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

struct Look {
    int rings;
    int spin;
    int particles;
    int pulse;
    int shift;
    GlowMode glow;
    Motif motif;
    int motifAmount;
};

// colors: bg, ground, line, object, blockMain, blockDetail, spike, decoA, decoB, pulse
StylePreset makePreset(
    char const* id, char const* name, char const* blurb, char const* notes,
    std::vector<std::string> aliases,
    std::array<char const*, 10> const& colors,
    Look const& look
) {
    StylePreset preset;
    preset.id = id;
    preset.name = name;
    preset.blurb = blurb;
    preset.notes = notes;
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
    plan.rings = look.rings;
    plan.ringSpin = look.spin;
    plan.particles = look.particles;
    plan.beatPulse = look.pulse;
    plan.colorShift = look.shift;
    plan.glow = look.glow;
    plan.motif = look.motif;
    plan.motifAmount = look.motifAmount;
    return preset;
}

} // namespace

// The six styles. Each one is tuned to look like the real level (palette, mood and its typical decoration).
// Aliases are matched in lowercase; ASCII aliases must be whole words.
std::vector<StylePreset> const& stylePresets() {
    static std::vector<StylePreset> const presets = [] {
        std::vector<StylePreset> list;
        list.push_back(makePreset(
            "nine-circles", "Nine Circles", "빨강·검정·흰색, 크게 도는 원, 비트마다 번쩍이는 빨간 배경",
            "Zobros' Nine Circles, the level the whole nine circles genre copies: black background and ground that "
            "flash red on every beat (strobing in the wave part), black blocks with white outlines, big red and "
            "white circles spinning behind the gameplay. Only red, black and white.",
            {"nine circles", "nine circle", "ninecircles", "nincircles", "nine-circles", "9 circles", "9circles",
             "나인서클", "나인 서클", "나인써클", "나인 써클"},
            {"#0A0000", "#000000", "#FF1A1A", "#FFFFFF", "#FFFFFF", "#000000", "#FFFFFF", "#E00000", "#FFFFFF", "#FF0000"},
            Look{7, 6, 3, 9, 0, GlowMode::On, Motif::None, 0}));
        list.push_back(makePreset(
            "sakupen-circles", "Sakupen Circles", "나인 서클 계열의 더 빡센 버전: 원이 더 많고 빠름, 남색·파랑·빨강",
            "Sakupen Circles by Diamond, a harder level of the nine circles genre: the Nine Circles look (black "
            "blocks with white outlines, strobing pulses) with more and faster spinning circles. This preset uses a "
            "dark navy background, blue circles and red spikes.",
            {"sakupen circles", "sakupen circle", "sakupencircles", "sakupen-circles", "sakupen",
             "사쿠펜서클", "사쿠펜 서클", "사쿠펜써클", "사쿠펜 써클", "사쿠펜"},
            {"#00040F", "#000000", "#00B4FF", "#FFFFFF", "#FFFFFF", "#000000", "#FF2A2A", "#0066FF", "#FF3030", "#0040FF"},
            Look{9, 8, 4, 10, 3, GlowMode::On, Motif::None, 0}));
        list.push_back(makePreset(
            "slaughterhouse", "Slaughterhouse", "핏빛 빨강·검정, 톱니 이빨, 흘러내리는 피, 묵직한 펄스",
            "IcEDCave's Slaughterhouse: a dark, terrifying, gory look. Near-black background, blood-red blocks and "
            "lights, jagged grinder teeth along the ground and the ceiling, dripping blood, a few spinning saws, "
            "heavy pulses.",
            {"slaughterhouse", "slaughter house", "slaughter", "슬로터하우스", "슬로터 하우스", "슬러터하우스", "슬로터",
             "도살장"},
            {"#0C0000", "#050000", "#A00000", "#FFFFFF", "#C40000", "#140000", "#FFFFFF", "#6A0000", "#FF2B2B", "#8A0000"},
            Look{2, 7, 5, 7, 1, GlowMode::Off, Motif::Thorns, 7}));
        list.push_back(makePreset(
            "tidal-wave", "Tidal Wave", "쨍한 하늘색·주황·보라, 출렁이는 파도, 평평한 블록, 물방울",
            "OniLink's Tidal Wave: very vibrant, saturated colors (sky blue, orange and yellow, purple), flat block "
            "decoration with little depth, flowing water waves in the background and bubbles.",
            {"tidal wave", "tidalwave", "tidal-wave", "tidal", "타이달웨이브", "타이달 웨이브", "타이달"},
            {"#1E9BFF", "#4A1FA8", "#FFD23F", "#FFFFFF", "#FF8C1A", "#5B23C8", "#FFFFFF", "#BDF4FF", "#FFFFFF", "#FFE08A"},
            Look{0, 0, 5, 5, 3, GlowMode::Off, Motif::Waves, 7}));
        list.push_back(makePreset(
            "grief", "Grief", "거의 검정·짙은 회색, 빨강·흰색 네온 빛줄기, 지옥 같은 분위기",
            "Grief, the hell-style successor of Ice Carbon Diablo X: cinematic, near-black and charcoal tones lit by "
            "red and white neon lines that give a constant sense of danger, embers in the air.",
            {"grief", "그리프", "그리이프"},
            {"#0A0A0C", "#18181C", "#FF2424", "#FFFFFF", "#F0F0F0", "#121215", "#FF2424", "#FF1E1E", "#FFFFFF", "#3C0000"},
            Look{0, 0, 5, 6, 1, GlowMode::On, Motif::Neon, 6}));
        list.push_back(makePreset(
            "amethyst", "Amethyst", "자수정 보라·라일락, 바닥과 천장의 크리스탈, 반짝이",
            "Amethyst: a purple gemstone theme. Deep violet background, amethyst-purple blocks with light lilac "
            "highlights, crystal clusters growing from the ground and hanging from the ceiling, glittering sparkles.",
            {"amethyst", "아메시스트", "아메지스트", "아메티스트", "자수정"},
            {"#12001F", "#1C0030", "#D6A3FF", "#FFFFFF", "#B266FF", "#22003F", "#E8C8FF", "#9D4EDD", "#E8C8FF", "#7B2CBF"},
            Look{0, 0, 4, 5, 1, GlowMode::On, Motif::Crystals, 7}));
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
        "- tidal wave 말고 grief 느낌으로\n"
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
    if (plan.motif != Motif::None && plan.motifAmount > 0) {
        char const* label = "장식";
        switch (plan.motif) {
            case Motif::Thorns: label = "톱니"; break;
            case Motif::Waves: label = "파도"; break;
            case Motif::Crystals: label = "크리스탈"; break;
            case Motif::Neon: label = "네온"; break;
            default: break;
        }
        add(label, plan.motifAmount);
    }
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

char const* motifName(Motif motif) {
    switch (motif) {
        case Motif::Thorns: return "thorns";
        case Motif::Waves: return "waves";
        case Motif::Crystals: return "crystals";
        case Motif::Neon: return "neon";
        default: return "none";
    }
}

} // namespace aimd
