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

// The six styles. Each one is tuned to look like the real level: palette, mood and its typical decoration.
// Aliases are lowercase English; the offline parser also accepts small typos.
std::vector<StylePreset> const& stylePresets() {
    static std::vector<StylePreset> const presets = [] {
        std::vector<StylePreset> list;
        list.push_back(makePreset(
            "nine-circles", "Nine Circles",
            "red, black and white, big spinning circles, and the background flashes red on every beat",
            "Zobros' Nine Circles, the level the whole nine circles genre copies: black background and ground that "
            "flash red on every beat (strobing in the wave part), black blocks with white outlines, big red and "
            "white circles spinning behind the gameplay. Only red, black and white.",
            {"nine circles", "nine circle", "ninecircles", "9 circles", "9circles"},
            {"#0D0000", "#000000", "#FF2A2A", "#FFFFFF", "#FFFFFF", "#000000", "#FFFFFF", "#FF0000", "#FFFFFF", "#FF0000"},
            Look{8, 7, 4, 10, 0, GlowMode::On, Motif::None, 0}));
        list.push_back(makePreset(
            "sakupen-circles", "Sakupen Circles",
            "a harder nine circles look: more and faster circles, deep navy with blue and red",
            "Sakupen Circles by Diamond, a harder level of the nine circles genre: the Nine Circles look (black "
            "blocks with white outlines, strobing pulses) with more and faster spinning circles. This preset uses a "
            "deep navy background, blue circles and red spikes.",
            {"sakupen circles", "sakupen circle", "sakupencircles", "sakupen"},
            {"#000616", "#000000", "#1EC8FF", "#FFFFFF", "#FFFFFF", "#000000", "#FF2A2A", "#0A6CFF", "#FF2F4F", "#0050FF"},
            Look{10, 9, 5, 10, 3, GlowMode::On, Motif::None, 0}));
        list.push_back(makePreset(
            "slaughterhouse", "Slaughterhouse",
            "blood red and black with grinder teeth, dripping blood and spinning saws",
            "IcEDCave's Slaughterhouse: a dark, terrifying, gory look. Near-black background, blood-red blocks and "
            "lights, jagged grinder teeth along the ground and the ceiling, dripping blood, spinning saws, heavy "
            "pulses.",
            {"slaughterhouse", "slaughter house", "slaughter"},
            {"#100000", "#060000", "#D00000", "#FFFFFF", "#E00000", "#1A0000", "#FFFFFF", "#8A0000", "#FF1E1E", "#B00000"},
            Look{3, 8, 6, 8, 1, GlowMode::On, Motif::Thorns, 9}));
        list.push_back(makePreset(
            "tidal-wave", "Tidal Wave",
            "bright sky blue, orange and purple with flowing water waves and bubbles",
            "OniLink's Tidal Wave: very vibrant, saturated colors (sky blue, orange and yellow, purple), flat block "
            "decoration with little depth, flowing water waves in the background and bubbles.",
            {"tidal wave", "tidalwave", "tidal"},
            {"#1593FF", "#4718B8", "#FFD000", "#FFFFFF", "#FF7A00", "#5A1FD6", "#FFFFFF", "#A8F1FF", "#FFFFFF", "#FFE066"},
            Look{0, 0, 7, 6, 3, GlowMode::Off, Motif::Waves, 9}));
        list.push_back(makePreset(
            "grief", "Grief",
            "near black and charcoal, lit by red and white neon beams",
            "Grief, the hell-style successor of Ice Carbon Diablo X: cinematic, near-black and charcoal tones lit by "
            "red and white neon lines that give a constant sense of danger, embers in the air.",
            {"grief"},
            {"#08080A", "#16161A", "#FF1A1A", "#FFFFFF", "#FFFFFF", "#101013", "#FF1A1A", "#FF0A0A", "#FFFFFF", "#4A0000"},
            Look{0, 0, 6, 7, 1, GlowMode::On, Motif::Neon, 9}));
        list.push_back(makePreset(
            "amethyst", "Amethyst",
            "deep purple and magenta with big glowing crystal clusters and sparkles",
            "Amethyst: a purple gemstone theme. Deep purple background, vivid amethyst blocks with pink-lilac "
            "highlights, big faceted crystal clusters growing from the ground and hanging from the ceiling, "
            "floating crystals and glittering sparkles.",
            {"amethyst", "amethist", "amythest", "amethyst crystal"},
            {"#1B0036", "#0E001F", "#F08CFF", "#FFFFFF", "#C04BFF", "#2B0059", "#FFB3F5", "#9B2CFF", "#FF6BE6", "#C800FF"},
            Look{0, 0, 7, 6, 2, GlowMode::On, Motif::Crystals, 9}));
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
    plan.reply = preset.name + " style: " + preset.blurb + ".";
    return plan;
}

std::string helpText() {
    std::string text =
        "Things you can say:\n"
        "- make it like amethyst (or any style below)\n"
        "- grief instead of tidal wave\n"
        "- black background, red spikes, pink circles\n"
        "- more circles, spin faster / no pulses / fewer particles\n"
        "- more intense / calmer / darker / brighter\n"
        "- more crystals / add neon beams / water waves\n"
        "- add a hard wave part / ship part 100 blocks long\n"
        "- bpm 150 / undo / clear\n"
        "Select blocks first to change only that part.\n"
        "Styles: ";
    bool first = true;
    for (auto const& preset : stylePresets()) {
        if (!first) text += ", ";
        text += preset.name;
        first = false;
    }
    return text;
}

std::string describePlan(Plan const& plan) {
    std::string text = plan.styleName + ":";
    bool first = true;
    auto add = [&](char const* label, int value) {
        text += first ? " " : ", ";
        first = false;
        text += label;
        text += " ";
        text += std::to_string(value);
    };
    add("circles", plan.rings);
    add("spin", plan.ringSpin);
    add("particles", plan.particles);
    add("pulses", plan.beatPulse);
    add("color shifts", plan.colorShift);
    if (plan.motif != Motif::None && plan.motifAmount > 0) {
        char const* label = "decoration";
        switch (plan.motif) {
            case Motif::Thorns: label = "teeth"; break;
            case Motif::Waves: label = "waves"; break;
            case Motif::Crystals: label = "crystals"; break;
            case Motif::Neon: label = "neon"; break;
            default: break;
        }
        add(label, plan.motifAmount);
    }
    if (plan.rainbow) text += ", rainbow";
    if (plan.glow == GlowMode::On) text += ", glow on";
    else if (plan.glow == GlowMode::Off) text += ", glow off";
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
