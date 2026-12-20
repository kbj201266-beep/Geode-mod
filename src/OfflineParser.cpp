// Offline mode: understands plain English requests without any network access, and always answers.
#include "StyleLibrary.hpp"
#include "TextUtil.hpp"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace aimd {

namespace {

constexpr size_t kNone = std::string::npos;

using Terms = std::vector<char const*>;

bool isWordByte(char c) {
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z');
}

// Lowercase, keeps letters, digits, '#' and '?', turns everything else into single spaces.
std::string normalize(std::string const& raw) {
    std::string out;
    out.reserve(raw.size());
    for (char ch : raw) {
        char c = ch;
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        if (c == '\'') continue;  // "don't" -> "dont"
        bool keep = isWordByte(c) || c == '#' || c == '?';
        if (!keep) c = ' ';
        if (c == ' ' && (out.empty() || out.back() == ' ')) continue;
        out.push_back(c);
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

struct Match {
    size_t pos = kNone;
    size_t len = 0;
    bool found() const { return pos != kNone; }
};

// Finds a whole-word term. A plural "s"/"es" is allowed unless the term starts with '='.
Match findTerm(std::string const& text, std::string_view term, size_t from = 0) {
    bool exact = false;
    if (!term.empty() && term.front() == '=') {
        exact = true;
        term.remove_prefix(1);
    }
    if (term.empty()) return {};
    size_t pos = text.find(term, from);
    while (pos != kNone) {
        size_t end = pos + term.size();
        bool leftOk = pos == 0 || !isWordByte(text[pos - 1]);
        bool rightOk = end >= text.size() || !isWordByte(text[end]);
        if (!rightOk && !exact) {
            for (std::string_view suffix : {"s", "es"}) {
                size_t e = end + suffix.size();
                if (text.compare(end, suffix.size(), suffix) == 0 && (e >= text.size() || !isWordByte(text[e]))) {
                    rightOk = true;
                    end = e;
                    break;
                }
            }
        }
        if (leftOk && rightOk) return Match{pos, end - pos};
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

void blankOut(std::string& text, size_t pos, size_t len) {
    text.replace(pos, len, std::string(len, ' '));
}

void blankTerms(std::string& text, Terms const& terms) {
    for (auto term : terms) {
        while (true) {
            Match m = findTerm(text, term);
            if (!m.found()) break;
            blankOut(text, m.pos, m.len);
        }
    }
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

// Edit distance, for small typos in style names ("nincircles", "slaughterhose").
int editDistance(std::string_view a, std::string_view b) {
    std::vector<int> prev(b.size() + 1);
    std::vector<int> cur(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) prev[j] = static_cast<int>(j);
    for (size_t i = 1; i <= a.size(); ++i) {
        cur[0] = static_cast<int>(i);
        for (size_t j = 1; j <= b.size(); ++j) {
            int cost = a[i - 1] == b[j - 1] ? 0 : 1;
            cur[j] = std::min<int>(std::min<int>(prev[j] + 1, cur[j - 1] + 1), prev[j - 1] + cost);
        }
        std::swap(prev, cur);
    }
    return prev[b.size()];
}

// ---------------------------------------------------------------- word lists

struct ColorWord {
    char const* name;
    Rgb color;
    Terms terms;
};

std::vector<ColorWord> const& colorWords() {
    static std::vector<ColorWord> const words = {
        {"dark red", Rgb{150, 0, 0}, {"dark red", "blood red", "maroon", "crimson"}},
        {"red", Rgb{255, 30, 30}, {"red", "scarlet"}},
        {"orange", Rgb{255, 130, 0}, {"orange"}},
        {"yellow", Rgb{255, 220, 0}, {"yellow"}},
        {"gold", Rgb{255, 190, 0}, {"gold", "golden"}},
        {"lime", Rgb{140, 255, 0}, {"lime"}},
        {"green", Rgb{20, 220, 70}, {"green", "emerald"}},
        {"cyan", Rgb{0, 225, 255}, {"cyan", "aqua", "turquoise", "teal", "mint"}},
        {"sky blue", Rgb{40, 170, 255}, {"sky blue", "light blue"}},
        {"blue", Rgb{20, 90, 255}, {"blue"}},
        {"navy", Rgb{12, 20, 110}, {"navy", "dark blue"}},
        {"indigo", Rgb{75, 0, 200}, {"indigo"}},
        {"purple", Rgb{150, 30, 255}, {"purple", "violet", "amethyst purple"}},
        {"lavender", Rgb{200, 160, 255}, {"lavender", "lilac"}},
        {"magenta", Rgb{255, 0, 210}, {"magenta", "fuchsia"}},
        {"pink", Rgb{255, 90, 200}, {"pink", "rose"}},
        {"white", Rgb{255, 255, 255}, {"white"}},
        {"silver", Rgb{190, 190, 200}, {"silver"}},
        {"gray", Rgb{110, 110, 115}, {"gray", "grey", "charcoal"}},
        {"black", Rgb{0, 0, 0}, {"black"}},
        {"brown", Rgb{120, 70, 30}, {"brown"}},
    };
    return words;
}

enum class Target { BG, Ground, Line, Block, Fill, Spike, Ring, Particle, Pulse, Deco };

struct TargetWord {
    Target target;
    char const* name;
    Terms terms;
};

std::vector<TargetWord> const& targetWords() {
    static std::vector<TargetWord> const words = {
        {Target::BG, "background", {"background", "bg", "=sky", "backdrop"}},
        {Target::Ground, "ground", {"ground", "floor"}},
        {Target::Line, "line", {"=line", "ground line"}},
        {Target::Block, "blocks", {"block", "outline", "platform", "wall"}},
        {Target::Fill, "block fill", {"fill", "inside", "inner", "detail"}},
        {Target::Spike, "spikes", {"spike", "obstacle", "hazard"}},
        {Target::Ring, "circles", {"circle", "ring", "orb", "saw"}},
        {Target::Particle, "particles", {"particle", "star", "sparkle", "dot", "ember", "bubble", "glitter"}},
        {Target::Pulse, "pulses", {"pulse", "flash", "strobe"}},
        {Target::Deco, "decoration", {"deco", "decoration", "crystal", "gem", "beam", "laser", "neon", "teeth",
                                      "thorn", "water", "waves"}},
    };
    return words;
}

enum class Feature { Rings, Spin, Particles, Pulse, Shift, Glow, Rainbow, Crystals, Thorns, Waves, Neon };
constexpr size_t kFeatureCount = 11;

struct FeatureWord {
    Feature feature;
    char const* name;
    Terms terms;
};

std::vector<FeatureWord> const& featureWords() {
    static std::vector<FeatureWord> const words = {
        {Feature::Rings, "circles", {"circle", "ring", "orb"}},
        {Feature::Spin, "spin", {"spin", "spinning", "rotate", "rotation", "rotating"}},
        {Feature::Particles, "particles", {"particle", "star", "sparkle", "glitter", "dot", "ember", "bubble"}},
        {Feature::Pulse, "pulses", {"pulse", "flash", "flashing", "strobe", "strobing", "beat"}},
        {Feature::Shift, "color shifts", {"color shift", "colour shift", "color change", "colour change",
                                          "changing color", "changing colour"}},
        {Feature::Glow, "glow", {"glow", "glowing", "shine", "shiny"}},
        {Feature::Rainbow, "rainbow", {"rainbow", "rgb", "multicolor", "multicolour"}},
        {Feature::Crystals, "crystals", {"crystal", "gem", "gemstone", "shard", "jewel"}},
        {Feature::Thorns, "teeth", {"teeth", "tooth", "thorn", "grinder", "saw", "blood", "drip", "gore", "hook"}},
        {Feature::Waves, "waves", {"=waves", "water", "ocean wave", "sea wave", "water wave"}},
        {Feature::Neon, "neon", {"neon", "beam", "laser", "light beam", "=lights"}},
    };
    return words;
}

Terms const kHelpWords = {"help", "command", "commands", "what can you do", "what do you do", "how do i", "how to",
                          "how does this work", "options", "instructions", "tutorial", "guide"};
Terms const kUndoWords = {"undo", "go back", "revert", "ctrl z", "take it back", "put it back", "previous one"};
Terms const kClearWords = {"clear", "remove all", "delete all", "remove everything", "delete everything", "wipe",
                           "reset", "erase", "remove the decoration", "remove decoration", "delete decoration",
                           "clean up", "start over"};
Terms const kHelloWords = {"hello", "=hi", "=hey", "=yo", "hiya", "sup", "good morning", "good evening", "greetings",
                           "howdy"};
Terms const kThanksWords = {"thanks", "thank you", "thx", "=ty", "appreciate"};
Terms const kPraiseWords = {"nice", "cool", "awesome", "great", "amazing", "perfect", "love it", "love this", "good job",
                            "wow", "beautiful", "gorgeous", "sick", "fire", "lit", "epic", "goated", "looks good"};
Terms const kComplainWords = {"ugly", "bad", "boring", "worse", "terrible", "awful", "hate", "meh", "not good",
                              "dont like", "do not like", "bland", "plain", "dull", "weird", "wrong", "not the same",
                              "doesnt look", "does not look", "not like", "nothing like"};
Terms const kImproveWords = {"prettier", "better", "nicer", "cooler", "improve", "upgrade", "polish", "fancier",
                             "more detail", "more detailed", "more beautiful", "make it pretty", "make it beautiful",
                             "make it good", "look good", "more professional"};
Terms const kIntenseWords = {"intense", "intensity", "bolder", "bold", "stronger", "richer", "rich", "vivid", "vibrant",
                             "saturated", "deeper", "punchier", "crazier", "crazy", "insane", "extreme", "flashy",
                             "more color", "more colour", "colorful", "colourful", "brighter colors", "hype", "louder",
                             "heavier", "more contrast"};
Terms const kCalmWords = {"calmer", "calm", "softer", "soft", "subtle", "simpler", "simple", "cleaner", "clean",
                          "minimal", "minimalist", "less busy", "toned down", "tone it down", "chill", "relaxed",
                          "lighter deco", "less stuff", "too much", "too busy"};
Terms const kRerollWords = {"again", "reroll", "re roll", "redo", "another one", "different layout", "shuffle",
                            "randomize", "new layout", "try again", "regenerate", "one more time", "remix"};
Terms const kRandomStyleWords = {"random style", "surprise me", "any style", "random", "you choose", "you pick",
                                 "your choice", "dealers choice", "whatever"};
Terms const kRecommendWords = {"recommend", "suggest", "which style", "what style", "best style", "favorite",
                               "favourite", "which one", "what should"};
Terms const kListWords = {"list", "styles", "what styles", "show styles", "all styles", "available"};
Terms const kVagueWords = {"design", "decorate", "deco", "style", "make it look", "make my level", "make the level",
                           "do something", "do it", "go", "start", "begin", "beautify", "make it"};
Terms const kOtherWords = {"another", "different", "other", "change", "switch", "next"};
Terms const kRequestWords = {"can you", "could you", "will you", "would you", "please", "pls", "plz", "i want",
                             "i need", "lets", "let us"};
Terms const kGenWords = {"part", "section", "gameplay", "segment", "path", "corridor", "level part"};
Terms const kGenVerbs = {"make", "add", "build", "create", "generate", "give me", "put", "need", "want"};
Terms const kDarkWords = {"darker", "=dark", "dim", "dimmer", "moody", "night"};
Terms const kBrightWords = {"brighter", "=bright", "lighter", "=light", "pastel"};
Terms const kYesWords = {"yes", "=yeah", "=yep", "=yup", "sure", "=ok", "okay", "=k", "alright", "do it", "go ahead",
                         "sounds good"};
Terms const kNoWords = {"=no", "=nope", "=nah", "not now", "never mind", "nevermind", "cancel"};
Terms const kWhoWords = {"who are you", "what are you", "your name", "are you ai", "are you a bot", "are you real",
                         "are you claude", "who made you"};
Terms const kHowAreYouWords = {"how are you", "how r u", "hows it going", "how is it going", "whats up", "wassup"};
Terms const kFunnyWords = {"lol", "lmao", "haha", "hahaha", "xd", "rofl", "joke", "funny"};
Terms const kSadWords = {"sad", "tired", "frustrated", "angry", "mad", "annoyed", "stuck"};
Terms const kKeepWords = {"keep", "same", "leave", "unchanged"};
Terms const kOffWords = {"=no", "remove", "without", "disable", "off", "stop", "none", "delete", "get rid", "kill",
                         "hide", "turn off", "dont want", "do not want", "zero"};
Terms const kDownWords = {"less", "fewer", "weaker", "reduce", "lower", "smaller", "decrease", "a bit", "a little",
                          "slightly", "tone down"};
Terms const kUpWords = {"more", "stronger", "lots", "lot of", "increase", "add", "bigger", "extra", "tons", "many",
                        "plenty", "intense", "bolder", "brighter", "give me", "want", "put", "with"};
Terms const kMaxWords = {"max", "maximum", "maxed", "all the way", "insane amount", "as many", "full"};
Terms const kFastWords = {"faster", "fast", "quick", "quicker", "quickly", "speed up"};
Terms const kSlowWords = {"slower", "slow", "slowly", "slow down"};
Terms const kQuestionStarts = {"what is", "whats", "what does", "tell me about", "describe", "explain", "what about",
                               "how does", "show me what"};

// Themes pick a style when the user describes a mood instead of naming a level.
struct Theme {
    char const* preset;
    bool strong;  // also switches away from an existing design
    Terms terms;
};

std::vector<Theme> const& themes() {
    static std::vector<Theme> const list = {
        {"slaughterhouse", true, {"scary", "horror", "creepy", "gory", "bloody", "butcher", "evil", "sinister",
                                  "terrifying", "nightmare", "spooky", "halloween"}},
        {"grief", true, {"hell", "hellish", "inferno", "demon", "demonic", "cinematic", "apocalypse", "doom",
                         "underworld", "danger", "dangerous", "flames"}},
        {"tidal-wave", true, {"ocean", "sea", "beach", "summer", "tropical", "underwater", "aquatic", "island",
                              "surf"}},
        {"amethyst", true, {"gemstone", "jewel", "magic", "magical", "fantasy", "fairy", "royal", "mystic",
                            "mystical", "galaxy", "dreamy"}},
        {"sakupen-circles", true, {"chaotic", "chaos", "harder circles", "faster circles"}},
        {"nine-circles", true, {"strobe level", "classic demon", "nine circles genre"}},
        {"amethyst", false, {"pretty", "beautiful", "cute", "elegant", "sparkly", "lovely"}},
        {"tidal-wave", false, {"happy", "cheerful", "fun", "bright", "colorful", "colourful", "sunny"}},
        {"grief", false, {"dark", "serious", "moody"}},
        {"nine-circles", false, {"intense", "extreme", "impossible", "demon level"}},
    };
    return list;
}

// ---------------------------------------------------------------- helpers

enum class Dir { Set, Up, Down, Off, Keep, Max };

Dir directionIn(std::string const& text, size_t from, size_t to) {
    if (from >= to || from >= text.size()) return Dir::Set;
    std::string part = text.substr(from, std::min<size_t>(to, text.size()) - from);
    if (hasAny(part, kKeepWords)) return Dir::Keep;
    if (hasAny(part, kOffWords)) return Dir::Off;
    if (hasAny(part, kMaxWords)) return Dir::Max;
    if (hasAny(part, kDownWords)) return Dir::Down;
    if (hasAny(part, kUpWords)) return Dir::Up;
    return Dir::Set;
}

int adjust(int value, Dir dir) {
    switch (dir) {
        case Dir::Off: return 0;
        case Dir::Max: return 10;
        case Dir::Down: return value > 0 ? std::max<int>(1, value - 3) : 0;
        case Dir::Up: return value == 0 ? 6 : std::min<int>(10, value + 3);
        case Dir::Keep: return value;
        default: return value == 0 ? 6 : value;
    }
}

// Blanks out speed words (and a "more"/"less" right before them) so that
// "make the circles spin faster" changes the spin speed, not the number of circles.
std::string stripSpeedWords(std::string text) {
    for (Terms const* list : {&kFastWords, &kSlowWords}) {
        for (auto term : *list) {
            while (true) {
                Match m = findTerm(text, term);
                if (!m.found()) break;
                blankOut(text, m.pos, m.len);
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
    if (start == end || end - start > 5) return -1;
    return std::atoi(text.substr(start, end - start).c_str());
}

int readNumberAfter(std::string const& text, size_t pos) {
    size_t i = pos;
    while (i < text.size() && text[i] == ' ') ++i;
    size_t start = i;
    while (i < text.size() && text[i] >= '0' && text[i] <= '9' && i - start < 5) ++i;
    if (i == start) return -1;
    return std::atoi(text.substr(start, i - start).c_str());
}

int parseBpm(std::string const& text) {
    for (char const* word : {"bpm", "tempo"}) {
        Match m = findTerm(text, word);
        if (!m.found()) continue;
        int value = readNumberAfter(text, m.pos + m.len);
        if (value < 0) value = readNumberBefore(text, m.pos);
        if (value >= 40 && value <= 400) return value;
    }
    return 0;
}

int parseLength(std::string const& text) {
    for (char const* unit : {"block", "column", "tile"}) {
        Match m = findTerm(text, unit);
        if (!m.found()) continue;
        int value = readNumberBefore(text, m.pos);
        if (value > 0) return value;
    }
    if (hasAny(text, {"long", "longer"})) return 140;
    if (hasAny(text, {"short", "shorter", "quick"})) return 45;
    return 0;
}

GenMode detectGen(std::string const& text) {
    if (hasAny(text, {"=wave"})) return GenMode::Wave;
    if (hasAny(text, {"=ship", "plane", "flying part", "fly part"})) return GenMode::Ship;
    if (hasAny(text, {"=cube", "jumping part", "platforming"})) return GenMode::Cube;
    return GenMode::None;
}

Difficulty detectDifficulty(std::string const& text, Difficulty fallback) {
    if (hasAny(text, {"extreme", "impossible", "insane", "demon", "hardest", "brutal"})) return Difficulty::Extreme;
    if (hasAny(text, {"hard", "harder", "difficult", "tough", "challenging"})) return Difficulty::Hard;
    if (hasAny(text, {"easy", "easier", "simple", "beginner", "chill"})) return Difficulty::Easy;
    if (hasAny(text, {"normal", "medium", "average"})) return Difficulty::Normal;
    return fallback;
}

bool parseHexWord(std::string const& text, size_t& pos, size_t& len, Rgb& out) {
    size_t at = text.find('#');
    while (at != kNone) {
        size_t end = at + 1;
        while (end < text.size() && isWordByte(text[end])) ++end;
        size_t digits = end - at - 1;
        if (digits == 6 || digits == 3) {
            Rgb const sentinel{1, 2, 3};
            Rgb c = parseHex(text.substr(at, end - at), sentinel);
            if (!(c.r == 1 && c.g == 2 && c.b == 3)) {
                pos = at;
                len = end - at;
                out = c;
                return true;
            }
        }
        at = text.find('#', end);
    }
    return false;
}

Rgb saturate(Rgb c, float satMul, float valMul) {
    float h = 0.f, s = 0.f, v = 0.f;
    toHsv(c, h, s, v);
    if (s < .08f) return scaleColor(c, valMul);  // keep black, white and grays neutral
    return fromHsv(h, std::min<float>(1.f, s * satMul), std::min<float>(1.f, v * valMul));
}

// Stronger colors and more of everything the style already has.
void intensify(Plan& plan) {
    auto& c = plan.colors;
    for (Rgb* color : {&c.line, &c.blockMain, &c.spike, &c.decoA, &c.decoB, &c.pulse, &c.object}) {
        *color = saturate(*color, 1.3f, 1.1f);
    }
    c.bg = saturate(c.bg, 1.25f, .8f);
    c.ground = saturate(c.ground, 1.2f, .75f);
    c.blockDetail = saturate(c.blockDetail, 1.2f, .8f);
    if (plan.rings > 0) plan.rings = std::min<int>(10, plan.rings + 2);
    if (plan.rings > 0) plan.ringSpin = std::min<int>(10, std::max<int>(plan.ringSpin, 5) + 1);
    plan.particles = std::min<int>(10, std::max<int>(plan.particles, 3) + 2);
    plan.beatPulse = std::min<int>(10, std::max<int>(plan.beatPulse, 4) + 2);
    if (plan.motif != Motif::None) plan.motifAmount = std::min<int>(10, std::max<int>(plan.motifAmount, 5) + 2);
    plan.glow = GlowMode::On;
    plan.levelColors |= kColorAll;
    plan.recolor = true;
}

void calmDown(Plan& plan) {
    auto& c = plan.colors;
    for (Rgb* color : {&c.line, &c.blockMain, &c.spike, &c.decoA, &c.decoB, &c.pulse, &c.object, &c.bg, &c.ground}) {
        *color = saturate(*color, .7f, 1.f);
    }
    plan.rings = plan.rings > 0 ? std::max<int>(1, plan.rings - 3) : 0;
    plan.ringSpin = plan.ringSpin > 0 ? std::max<int>(1, plan.ringSpin - 3) : 0;
    plan.particles = std::max<int>(0, plan.particles - 3);
    plan.beatPulse = std::max<int>(0, plan.beatPulse - 4);
    plan.colorShift = std::max<int>(0, plan.colorShift - 2);
    if (plan.motif != Motif::None) plan.motifAmount = std::max<int>(2, plan.motifAmount - 3);
    plan.levelColors |= kColorAll;
}

void applyAccent(Plan& plan, Rgb color) {
    auto& c = plan.colors;
    Rgb const white{255, 255, 255};
    if (lumaOf(color) < .08f) {
        c.bg = color;
        c.ground = color;
        plan.levelColors |= kColorBG | kColorGround;
        return;
    }
    c.blockMain = color;
    c.object = color;
    c.line = color;
    c.spike = mixColor(color, white, .35f);
    c.decoA = color;
    c.decoB = mixColor(color, white, .45f);
    c.pulse = scaleColor(color, .55f);
    c.bg = mixColor(Rgb{6, 6, 10}, color, .12f);
    c.ground = mixColor(Rgb{0, 0, 0}, color, .08f);
    plan.levelColors |= kColorAll;
    plan.recolor = true;
}

void applyTarget(Plan& plan, Target target, Rgb color) {
    auto& c = plan.colors;
    Rgb const white{255, 255, 255};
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
                plan.rings = 6;
                plan.ringSpin = std::max<int>(plan.ringSpin, 5);
            }
            break;
        case Target::Particle:
            c.decoB = color;
            if (plan.particles == 0) plan.particles = 6;
            break;
        case Target::Pulse:
            c.pulse = color;
            if (plan.beatPulse == 0) plan.beatPulse = 6;
            break;
        case Target::Deco:
            c.decoA = color;
            c.decoB = mixColor(color, white, .45f);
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

std::string styleList() {
    std::string out;
    auto const& presets = stylePresets();
    for (size_t i = 0; i < presets.size(); ++i) {
        if (i > 0) out += i + 1 == presets.size() ? " and " : ", ";
        out += presets[i].name;
    }
    return out;
}

StylePreset const* currentPreset(Plan const& base) {
    for (auto const& preset : stylePresets()) {
        if (preset.name == base.styleName) return &preset;
    }
    return nullptr;
}

StylePreset const* nextPreset(Plan const& base, unsigned counter) {
    auto const& presets = stylePresets();
    StylePreset const* current = currentPreset(base);
    size_t start = 0;
    for (size_t i = 0; i < presets.size(); ++i) {
        if (&presets[i] == current) start = i;
    }
    size_t step = 1 + counter % (presets.size() - 1);
    return &presets[(start + step) % presets.size()];
}

struct StyleHit {
    StylePreset const* preset = nullptr;
    size_t pos = kNone;
    size_t len = 0;
    bool negated = false;
};

// Finds every style name in the text: exact aliases first, then names with a small typo.
std::vector<StyleHit> findStyles(std::string const& text) {
    std::vector<StyleHit> hits;
    for (auto const& preset : stylePresets()) {
        for (auto const& alias : preset.aliases) {
            size_t from = 0;
            while (true) {
                Match m = findTerm(text, alias, from);
                if (!m.found()) break;
                hits.push_back(StyleHit{&preset, m.pos, m.len, false});
                from = m.pos + 1;
            }
        }
    }
    // typos: compare single words and pairs of words with the name written without spaces
    struct Word {
        size_t pos;
        size_t len;
    };
    std::vector<Word> words;
    for (size_t i = 0; i < text.size();) {
        if (!isWordByte(text[i])) {
            ++i;
            continue;
        }
        size_t start = i;
        while (i < text.size() && isWordByte(text[i])) ++i;
        words.push_back(Word{start, i - start});
    }
    for (auto const& preset : stylePresets()) {
        std::string compact;
        for (char ch : preset.name) {
            if (ch >= 'A' && ch <= 'Z') compact.push_back(static_cast<char>(ch - 'A' + 'a'));
            else if (isWordByte(ch)) compact.push_back(ch);
        }
        if (compact.size() < 6) continue;
        int allowed = compact.size() >= 10 ? 2 : 1;
        for (size_t w = 0; w < words.size(); ++w) {
            for (size_t span = 1; span <= 2 && w + span <= words.size(); ++span) {
                size_t pos = words[w].pos;
                size_t end = words[w + span - 1].pos + words[w + span - 1].len;
                std::string joined;
                for (size_t k = w; k < w + span; ++k) joined += text.substr(words[k].pos, words[k].len);
                if (joined.size() + 2 < compact.size() || joined.size() > compact.size() + 2) continue;
                if (editDistance(joined, compact) <= allowed) {
                    bool known = false;
                    for (auto const& h : hits) {
                        if (h.pos <= pos && pos < h.pos + h.len) known = true;
                    }
                    if (!known) hits.push_back(StyleHit{&preset, pos, end - pos, false});
                }
            }
        }
    }
    // "not grief", "no tidal wave", "without slaughterhouse"
    for (auto& hit : hits) {
        size_t p = hit.pos;
        while (p > 0 && text[p - 1] == ' ') --p;
        for (std::string_view neg : {"not", "no", "without", "instead of", "rather than", "except", "but not"}) {
            if (p >= neg.size() && text.compare(p - neg.size(), neg.size(), neg) == 0 &&
                (p == neg.size() || !isWordByte(text[p - neg.size() - 1]))) {
                hit.negated = true;
            }
        }
    }
    std::sort(hits.begin(), hits.end(), [](StyleHit const& a, StyleHit const& b) { return a.pos < b.pos; });
    return hits;
}

std::string describeStyle(StylePreset const& preset) {
    return preset.name + ": " + preset.blurb + ". Say \"make it like " + preset.name +
        "\" or tap its button to use it.";
}

std::string fallbackReply(std::string const& text, bool fresh) {
    std::string quote = text.size() > 40 ? text.substr(0, 40) + "..." : text;
    std::string reply = "I'm not sure what \"" + quote + "\" means for your level, but I can help! Try:\n"
        "- make it like amethyst\n"
        "- more crystals, stronger colors\n"
        "- pink circles, black background\n"
        "- add a hard wave part";
    if (fresh) reply += "\nOr tap one of the style buttons below.";
    return reply;
}

} // namespace

Plan parseOffline(std::string const& rawText, Plan const& base, bool fresh) {
    static unsigned s_counter = 0;
    ++s_counter;

    std::string ascii = asciiOnly(trimText(rawText));
    std::string text = normalize(ascii);
    Plan plan = base;
    plan.reply.clear();
    plan.action = Action::Chat;
    plan.gen = GenMode::None;

    if (text.empty()) {
        bool hadOther = !trimText(rawText).empty();
        plan.reply = hadOther
            ? "Sorry, I can only read English letters here. Try: make it like amethyst"
            : "Tell me what to do! For example: make it like amethyst";
        return plan;
    }
    bool question = text.find('?') != kNone;
    std::string clean = text;
    for (auto& ch : clean) {
        if (ch == '?' || ch == '#') ch = ' ';
    }

    // ---- simple commands first
    if (hasAny(clean, kUndoWords)) {
        plan.action = Action::Undo;
        plan.reply = "Okay, undoing the last change.";
        return plan;
    }

    // ---- style names
    auto styleHits = findStyles(clean);
    StylePreset const* style = nullptr;
    bool preferFirst = hasAny(clean, {"instead of", "rather than"});
    for (auto const& hit : styleHits) {
        if (hit.negated) continue;
        if (!style || !preferFirst) style = hit.preset;  // last one wins: "from grief to amethyst"
    }
    // blank style names so words inside them ("tidal WAVE", "nine CIRCLES") are not read as commands
    std::string work = clean;
    for (auto const& hit : styleHits) blankOut(work, hit.pos, hit.len);

    // gameplay parts ("add a hard wave part"): their difficulty words are not about the look
    GenMode gen = detectGen(work);
    bool genIntent = hasAny(work, kGenWords) || hasAny(work, kGenVerbs);
    bool genRequest = gen != GenMode::None && genIntent;
    bool request = hasAny(work, kRequestWords);

    // a question about a style: describe it
    bool asksAbout = hasAny(work, kQuestionStarts) && !hasAny(work, {"make", "apply", "use", "change", "switch",
                                                                     "turn", "do it"});
    if (style && asksAbout) {
        plan.reply = describeStyle(*style);
        return plan;
    }
    if (hasAny(work, kHelpWords) && !style) {
        plan.reply = helpText();
        return plan;
    }
    if (!style && hasAny(work, kListWords) && !hasAny(work, {"make", "add", "more", "less"})) {
        plan.reply = "I have 6 styles: " + styleList() + ". Tap a button below or say \"make it like grief\".";
        return plan;
    }
    if (!style && hasAny(work, kRecommendWords)) {
        plan.reply = "For something pretty try Amethyst. For hard demon vibes try Nine Circles or Sakupen Circles. "
            "Scary: Slaughterhouse. Bright and fun: Tidal Wave. Dark and cinematic: Grief. "
            "Say the name and I'll build it!";
        return plan;
    }

    std::vector<std::string> notes;
    bool designChanged = false;
    bool rebuilt = false;
    if (style) {
        plan = applyPreset(*style, base);
        designChanged = true;
        rebuilt = true;
    }

    // ---- moods ("make it scary") pick a style when no level was named
    bool colorAsked = false;
    {
        auto colorHits = collectHits(work, colorWords());
        size_t hp = 0, hl = 0;
        Rgb hc;
        colorAsked = !colorHits.empty() || parseHexWord(text, hp, hl, hc);
    }
    if (!style && !genRequest) {
        bool anyFeature = !collectHits(work, featureWords()).empty();
        for (auto const& theme : themes()) {
            if (!hasAny(work, theme.terms)) continue;
            bool allowed = theme.strong ? (!anyFeature || fresh) : (fresh && !colorAsked && !anyFeature);
            if (!allowed) continue;
            style = findPreset(theme.preset);
            if (style) {
                plan = applyPreset(*style, base);
                designChanged = true;
                rebuilt = true;
            }
            break;
        }
    }
    if (!style && hasAny(work, kRandomStyleWords)) {
        style = nextPreset(base, s_counter);
        plan = applyPreset(*style, base);
        designChanged = true;
        rebuilt = true;
    }

    // ---- colors, attached to the nearest target word
    auto const& colors = colorWords();
    auto const& targets = targetWords();
    auto colorHits = collectHits(work, colors);
    auto targetHits = collectHits(work, targets);
    struct ColorUse {
        size_t pos;
        size_t len;
        Rgb color;
        std::string name;
    };
    std::vector<ColorUse> uses;
    for (auto const& hit : colorHits) {
        uses.push_back(ColorUse{hit.pos, hit.len, colors[static_cast<size_t>(hit.index)].color,
                                colors[static_cast<size_t>(hit.index)].name});
    }
    {
        size_t hp = 0, hl = 0;
        Rgb hc;
        if (parseHexWord(text, hp, hl, hc)) uses.push_back(ColorUse{hp, hl, hc, toHex(hc)});  // '#' is kept in text
    }
    // the words that are left once colors are taken out ("dark red" is a color, not "darker")
    std::string feel = work;
    for (auto const& use : uses) blankOut(feel, use.pos, use.len);
    for (auto const& use : uses) {
        int best = -1;
        size_t bestDist = 30;
        for (size_t t = 0; t < targetHits.size(); ++t) {
            auto const& target = targetHits[t];
            size_t dist = 0;
            if (target.pos >= use.pos + use.len) dist = target.pos - (use.pos + use.len);       // "red spikes"
            else if (target.pos + target.len <= use.pos) dist = use.pos - (target.pos + target.len) + 6;  // "spikes red"
            else continue;
            if (dist < bestDist) {
                bestDist = dist;
                best = static_cast<int>(t);
            }
        }
        if (best >= 0) {
            auto const& target = targets[static_cast<size_t>(targetHits[static_cast<size_t>(best)].index)];
            applyTarget(plan, target.target, use.color);
            notes.push_back(use.name + " " + target.name);
        }
        else {
            applyAccent(plan, use.color);
            notes.push_back(use.name + " theme");
            if (!style) plan.styleName = "Custom";
        }
        designChanged = true;
    }

    // ---- features: circles, particles, pulses, glow, the style decorations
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
        if (plan.rings == 0) plan.rings = 6;
        notes.push_back("spin " + std::to_string(plan.ringSpin));
        designChanged = true;
        spinHandled = true;
    }
    std::string dirText = stripSpeedWords(work);
    bool handled[kFeatureCount] = {};
    for (size_t i = 0; i < featureHits.size(); ++i) {
        auto const& hit = featureHits[i];
        auto const& word = features[static_cast<size_t>(hit.index)];
        auto slot = static_cast<size_t>(word.feature);
        if (handled[slot]) continue;
        if (word.feature == Feature::Spin && spinHandled) continue;
        handled[slot] = true;

        size_t afterEnd = i + 1 < featureHits.size() ? featureHits[i + 1].pos : dirText.size();
        size_t beforeStart = i > 0 ? featureHits[i - 1].pos + featureHits[i - 1].len : 0;
        Dir dir = directionIn(dirText, beforeStart, hit.pos);  // "more circles", "no pulses"
        if (dir == Dir::Set) dir = directionIn(dirText, hit.pos + hit.len, afterEnd);  // "pulses off"
        if (dir == Dir::Keep) continue;
        // "8 circles" or "circles 8"
        int number = readNumberBefore(dirText, hit.pos);
        if (number < 0) number = readNumberAfter(dirText, hit.pos + hit.len);

        if (word.feature == Feature::Glow) {
            plan.glow = (dir == Dir::Off || dir == Dir::Down) ? GlowMode::Off : GlowMode::On;
            notes.push_back(plan.glow == GlowMode::On ? "glow on" : "glow off");
            designChanged = true;
            continue;
        }
        if (word.feature == Feature::Rainbow) {
            plan.rainbow = !(dir == Dir::Off || dir == Dir::Down);
            notes.push_back(plan.rainbow ? "rainbow on" : "rainbow off");
            designChanged = true;
            continue;
        }
        Motif motif = Motif::None;
        switch (word.feature) {
            case Feature::Crystals: motif = Motif::Crystals; break;
            case Feature::Thorns: motif = Motif::Thorns; break;
            case Feature::Waves: motif = Motif::Waves; break;
            case Feature::Neon: motif = Motif::Neon; break;
            default: break;
        }
        if (motif != Motif::None) {
            if (dir == Dir::Off) {
                if (plan.motif == motif) plan.motifAmount = 0;
            }
            else {
                int current = plan.motif == motif ? plan.motifAmount : 0;
                plan.motif = motif;
                plan.motifAmount = number >= 0 && number <= 10 ? number : adjust(current, dir);
                if (plan.motifAmount == 0) plan.motifAmount = 6;
            }
            notes.push_back(std::string(word.name) + " " +
                (plan.motif == motif && plan.motifAmount > 0 ? std::to_string(plan.motifAmount) : std::string("off")));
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
        *value = number >= 0 && number <= 10 && dir != Dir::Off ? number : adjust(*value, dir);
        notes.push_back(std::string(word.name) + " " + (*value == 0 ? std::string("off") : std::to_string(*value)));
        designChanged = true;
    }
    if (plan.ringSpin > 0 && plan.rings == 0 && handled[static_cast<size_t>(Feature::Spin)]) plan.rings = 6;

    // ---- overall feel
    bool complain = !genRequest && hasAny(feel, kComplainWords);
    bool improve = !genRequest && hasAny(feel, kImproveWords);
    bool intense = !genRequest && hasAny(feel, kIntenseWords);
    bool calm = !genRequest && hasAny(feel, kCalmWords);
    if ((improve || complain || intense) && !style && fresh && !designChanged) {
        // nothing designed yet: start from the prettiest style
        style = findPreset(intense ? "nine-circles" : "amethyst");
        if (style) {
            plan = applyPreset(*style, base);
            designChanged = true;
            rebuilt = true;
        }
    }
    if (intense || improve || complain) {
        intensify(plan);
        notes.push_back(intense ? "stronger colors and more of everything" : "bolder colors, more detail, new layout");
        designChanged = true;
    }
    else if (calm) {
        calmDown(plan);
        notes.push_back("calmer and cleaner");
        designChanged = true;
    }
    if (hasAny(feel, kDarkWords) && !intense) {
        plan.colors.bg = scaleColor(plan.colors.bg, .5f);
        plan.colors.ground = scaleColor(plan.colors.ground, .5f);
        plan.colors.blockDetail = scaleColor(plan.colors.blockDetail, .6f);
        plan.levelColors |= kColorBG | kColorGround;
        notes.push_back("darker");
        designChanged = true;
    }
    else if (hasAny(feel, kBrightWords) && !intense) {
        Rgb const white{255, 255, 255};
        plan.colors.bg = mixColor(plan.colors.bg, white, .2f);
        plan.colors.ground = mixColor(plan.colors.ground, white, .2f);
        plan.levelColors |= kColorBG | kColorGround;
        notes.push_back("brighter");
        designChanged = true;
    }

    // ---- music
    int bpm = parseBpm(work);
    if (bpm > 0) {
        plan.bpm = bpm;
        notes.push_back("BPM " + std::to_string(bpm));
        designChanged = true;
    }

    // ---- "again" / "another layout": same plan, new random layout
    bool reroll = hasAny(work, kRerollWords);
    if (reroll && !designChanged && gen == GenMode::None) {
        if (!fresh) {
            plan.action = Action::Design;
            plan.hasStyle = true;
            plan.reply = "Here's a new layout of " + plan.styleName + "!";
            return plan;
        }
        style = nextPreset(base, s_counter);
        plan = applyPreset(*style, base);
        designChanged = true;
        rebuilt = true;
    }

    // ---- vague "design my level": keep the current style, or pick one
    if (!designChanged && gen == GenMode::None && hasAny(work, kVagueWords) && (!question || request)) {
        StylePreset const* pick = nullptr;
        StylePreset const* current = currentPreset(base);
        if (hasAny(work, kOtherWords) || !current) pick = current ? nextPreset(base, s_counter) : findPreset("amethyst");
        else pick = current;
        if (pick) {
            plan = applyPreset(*pick, base);
            style = pick;
            designChanged = true;
            rebuilt = true;
        }
    }

    // ---- nothing to build: still answer
    if (!designChanged && gen == GenMode::None) {
        if (hasAny(work, kClearWords)) {
            plan.action = Action::Clear;
            plan.reply = "Okay, removing everything I added. Your blocks and colors stay.";
            return plan;
        }
        if (hasAny(work, kHelpWords)) plan.reply = helpText();
        else if (hasAny(work, kWhoWords)) {
            plan.reply = "I'm the AI Map Designer, a level decorator living in your editor. Name a style or "
                "describe a look and I'll build it in a second.";
        }
        else if (hasAny(work, kHowAreYouWords)) plan.reply = "Doing great and ready to design! What should we make?";
        else if (hasAny(work, kThanksWords)) plan.reply = "You're welcome! Want to tweak anything else?";
        else if (hasAny(work, kPraiseWords)) {
            plan.reply = "Thank you! Say \"stronger\" for even bolder colors, or \"again\" for a new layout.";
        }
        else if (hasAny(work, kHelloWords)) {
            plan.reply = "Hi! Which style should I build? " + styleList() + ".";
        }
        else if (hasAny(work, kFunnyWords)) plan.reply = "Haha! Let's make something cool. Try: make it like grief";
        else if (hasAny(work, kSadWords)) {
            plan.reply = "Sorry it's a rough moment. Let me help: tap a style button and I'll do the work.";
        }
        else if (hasAny(work, kNoWords)) plan.reply = "No problem. Tell me whenever you want a change.";
        else if (hasAny(work, kYesWords)) {
            plan.reply = fresh ? "Great! Which style? " + styleList() + "."
                               : "Great! Say what to change, like \"more glow\" or \"pink spikes\".";
        }
        else if (question) {
            plan.reply = "Good question! I can restyle your level (" + styleList() +
                "), change any color, add circles, particles, pulses, crystals, neon or waves, and build wave, "
                "ship or cube parts. Ask me to do any of these.";
        }
        else plan.reply = fallbackReply(ascii, fresh);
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
            std::string(genModeName(gen)) + " part, " + std::to_string(plan.genLength) + " blocks, " +
            difficultyName(plan.difficulty));
    }
    else {
        plan.action = Action::Design;
        plan.hasStyle = true;
        if (plan.styleName.empty()) plan.styleName = "Custom";
    }

    std::string prefix;
    if (rebuilt && style) prefix = style->name + " style: " + style->blurb + ".";
    else if (plan.action == Action::Generate) prefix = "Building a new part!";
    else if (complain) prefix = "Sorry about that! Making it bolder and richer.";
    else prefix = "Got it!";
    std::string details = joinNotes(notes);
    plan.reply = details.empty() ? prefix : prefix + "\nChanges: " + details;
    return plan;
}

} // namespace aimd
