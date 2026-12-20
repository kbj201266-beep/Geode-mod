#include "PlanJson.hpp"
#include "StyleLibrary.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

namespace aimd {

namespace {

bool has(matjson::Value const& v, std::string_view key) {
    return v.isObject() && v.contains(key);
}

std::string getString(matjson::Value const& v, std::string_view key, std::string const& fallback) {
    if (!has(v, key)) return fallback;
    auto const& f = v[key];
    if (!f.isString()) return fallback;
    return f.asString().unwrapOr(fallback);
}

int getInt(matjson::Value const& v, std::string_view key, int fallback, int lo, int hi) {
    if (!has(v, key)) return fallback;
    auto const& f = v[key];
    if (!f.isNumber()) return fallback;
    double d = f.asDouble().unwrapOr(static_cast<double>(fallback));
    if (!std::isfinite(d)) return fallback;
    d = std::clamp(d, static_cast<double>(lo), static_cast<double>(hi));
    return static_cast<int>(std::lround(d));
}

bool getBool(matjson::Value const& v, std::string_view key, bool fallback) {
    if (!has(v, key)) return fallback;
    auto const& f = v[key];
    if (!f.isBool()) return fallback;
    return f.asBool().unwrapOr(fallback);
}

Rgb getColor(matjson::Value const& v, std::string_view key, Rgb fallback) {
    if (!has(v, key)) return fallback;
    auto const& f = v[key];
    if (!f.isString()) return fallback;
    return parseHex(f.asString().unwrapOr(std::string()), fallback);
}

} // namespace

char const* actionName(Action action) {
    switch (action) {
        case Action::Design: return "design";
        case Action::Generate: return "generate";
        case Action::Undo: return "undo";
        case Action::Clear: return "clear";
        default: return "chat";
    }
}

char const* glowName(GlowMode glow) {
    switch (glow) {
        case GlowMode::On: return "on";
        case GlowMode::Off: return "off";
        default: return "keep";
    }
}

matjson::Value planToJson(Plan const& plan, bool includeInternal) {
    matjson::Value colors = matjson::Value::object();
    colors["bg"] = toHex(plan.colors.bg);
    colors["ground"] = toHex(plan.colors.ground);
    colors["line"] = toHex(plan.colors.line);
    colors["object"] = toHex(plan.colors.object);
    colors["block_main"] = toHex(plan.colors.blockMain);
    colors["block_detail"] = toHex(plan.colors.blockDetail);
    colors["spike"] = toHex(plan.colors.spike);
    colors["deco_a"] = toHex(plan.colors.decoA);
    colors["deco_b"] = toHex(plan.colors.decoB);
    colors["pulse"] = toHex(plan.colors.pulse);

    matjson::Value gen = matjson::Value::object();
    gen["mode"] = std::string(genModeName(plan.gen));
    gen["length_blocks"] = plan.genLength;
    gen["difficulty"] = std::string(difficultyName(plan.difficulty));

    matjson::Value v = matjson::Value::object();
    v["reply"] = plan.reply;
    v["action"] = std::string(actionName(plan.action));
    v["style_name"] = plan.styleName;
    v["colors"] = colors;
    v["set_level_colors"] = plan.levelColors != 0;
    v["recolor_blocks"] = plan.recolor;
    v["rings"] = plan.rings;
    v["ring_spin"] = plan.ringSpin;
    v["particles"] = plan.particles;
    v["beat_pulse"] = plan.beatPulse;
    v["color_shift"] = plan.colorShift;
    v["rainbow"] = plan.rainbow;
    v["motif"] = std::string(motifName(plan.motif));
    v["motif_amount"] = plan.motifAmount;
    v["glow"] = std::string(glowName(plan.glow));
    v["bpm"] = plan.bpm;
    v["generate"] = gen;
    if (includeInternal) {
        v["level_color_bits"] = static_cast<int>(plan.levelColors);
    }
    return v;
}

Plan planFromJson(matjson::Value const& v, Plan const& base) {
    Plan plan = base;
    plan.reply = getString(v, "reply", "");

    auto action = getString(v, "action", "chat");
    if (action == "design") plan.action = Action::Design;
    else if (action == "generate") plan.action = Action::Generate;
    else if (action == "undo") plan.action = Action::Undo;
    else if (action == "clear") plan.action = Action::Clear;
    else plan.action = Action::Chat;

    plan.styleName = getString(v, "style_name", base.styleName);
    if (plan.styleName.empty()) plan.styleName = "Custom";

    if (has(v, "colors")) {
        auto const& colors = v["colors"];
        auto& c = plan.colors;
        c.bg = getColor(colors, "bg", c.bg);
        c.ground = getColor(colors, "ground", c.ground);
        c.line = getColor(colors, "line", c.line);
        c.object = getColor(colors, "object", c.object);
        c.blockMain = getColor(colors, "block_main", c.blockMain);
        c.blockDetail = getColor(colors, "block_detail", c.blockDetail);
        c.spike = getColor(colors, "spike", c.spike);
        c.decoA = getColor(colors, "deco_a", c.decoA);
        c.decoB = getColor(colors, "deco_b", c.decoB);
        c.pulse = getColor(colors, "pulse", c.pulse);
    }

    if (has(v, "level_color_bits")) {
        plan.levelColors = static_cast<uint32_t>(getInt(v, "level_color_bits", 0, 0, static_cast<int>(kColorAll)));
    }
    else {
        plan.levelColors = getBool(v, "set_level_colors", base.levelColors != 0) ? static_cast<uint32_t>(kColorAll) : 0u;
    }
    plan.recolor = getBool(v, "recolor_blocks", base.recolor);
    plan.rings = getInt(v, "rings", base.rings, 0, 10);
    plan.ringSpin = getInt(v, "ring_spin", base.ringSpin, 0, 10);
    plan.particles = getInt(v, "particles", base.particles, 0, 10);
    plan.beatPulse = getInt(v, "beat_pulse", base.beatPulse, 0, 10);
    plan.colorShift = getInt(v, "color_shift", base.colorShift, 0, 10);
    plan.rainbow = getBool(v, "rainbow", base.rainbow);

    auto motif = getString(v, "motif", motifName(base.motif));
    if (motif == "thorns") plan.motif = Motif::Thorns;
    else if (motif == "waves") plan.motif = Motif::Waves;
    else if (motif == "crystals") plan.motif = Motif::Crystals;
    else if (motif == "neon") plan.motif = Motif::Neon;
    else plan.motif = Motif::None;
    plan.motifAmount = getInt(v, "motif_amount", base.motifAmount, 0, 10);

    auto glow = getString(v, "glow", "keep");
    if (glow == "on") plan.glow = GlowMode::On;
    else if (glow == "off") plan.glow = GlowMode::Off;
    else plan.glow = GlowMode::Keep;

    plan.bpm = getInt(v, "bpm", base.bpm, 0, 400);
    if (plan.bpm > 0 && plan.bpm < 40) plan.bpm = 0;

    plan.gen = GenMode::None;
    if (has(v, "generate")) {
        auto const& gen = v["generate"];
        auto mode = getString(gen, "mode", "none");
        if (mode == "cube") plan.gen = GenMode::Cube;
        else if (mode == "ship") plan.gen = GenMode::Ship;
        else if (mode == "wave") plan.gen = GenMode::Wave;
        plan.genLength = getInt(gen, "length_blocks", 80, 20, 300);
        auto difficulty = getString(gen, "difficulty", "normal");
        if (difficulty == "easy") plan.difficulty = Difficulty::Easy;
        else if (difficulty == "hard") plan.difficulty = Difficulty::Hard;
        else if (difficulty == "extreme") plan.difficulty = Difficulty::Extreme;
        else plan.difficulty = Difficulty::Normal;
    }
    if (plan.action == Action::Generate && plan.gen == GenMode::None) plan.action = Action::Design;
    plan.hasStyle = true;
    return plan;
}

} // namespace aimd
