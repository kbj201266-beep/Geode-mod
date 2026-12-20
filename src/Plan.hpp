#pragma once

#include <cstdint>
#include <string>

namespace aimd {

struct Rgb {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
};

// Colors of one design. The style channels 991-996 are always written,
// the level colors (background, ground, line, object) only when the plan asks for it.
struct Palette {
    Rgb bg{10, 10, 10};
    Rgb ground{0, 0, 0};
    Rgb line{255, 255, 255};
    Rgb object{255, 255, 255};
    Rgb blockMain{255, 255, 255};
    Rgb blockDetail{0, 0, 0};
    Rgb spike{255, 255, 255};
    Rgb decoA{160, 160, 160};
    Rgb decoB{255, 255, 255};
    Rgb pulse{60, 60, 60};
};

// Which level start colors a plan changes.
enum LevelColorBits : uint32_t {
    kColorBG = 1u << 0,
    kColorGround = 1u << 1,
    kColorLine = 1u << 2,
    kColorObject = 1u << 3,
    kColorAll = kColorBG | kColorGround | kColorLine | kColorObject,
};

enum class Action { Chat, Design, Generate, Undo, Clear };
enum class GenMode { None, Cube, Ship, Wave };
enum class Difficulty { Easy, Normal, Hard, Extreme };
enum class GlowMode { Keep, On, Off };
// The decoration that gives a style its own look, besides the spinning circles.
enum class Motif { None, Thorns, Waves, Crystals, Neon };

// Everything the designer can do in one step. Built by the offline parser,
// by a quick style button, or by Claude (as JSON).
struct Plan {
    std::string reply;
    Action action = Action::Chat;
    std::string styleName = "Custom";
    bool hasStyle = false;      // the design fields below should be applied
    Palette colors;
    uint32_t levelColors = 0;   // LevelColorBits
    bool recolor = false;       // move existing objects onto the style channels
    int rings = 0;              // 0-10 spinning circle decorations
    int ringSpin = 0;           // 0-10 spin speed
    int particles = 0;          // 0-10 background particles
    int beatPulse = 0;          // 0-10 flash on the beat
    int colorShift = 0;         // 0-10 color changes over the level
    bool rainbow = false;
    GlowMode glow = GlowMode::Keep;
    Motif motif = Motif::None;  // teeth, waves, crystals or neon beams
    int motifAmount = 0;        // 0-10
    int bpm = 0;                // 0 = use the mod setting
    GenMode gen = GenMode::None;
    int genLength = 80;         // in blocks (30 units each)
    Difficulty difficulty = Difficulty::Normal;
};

} // namespace aimd
