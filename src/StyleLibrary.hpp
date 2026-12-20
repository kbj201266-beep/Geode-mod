#pragma once

#include "Plan.hpp"

#include <string>
#include <vector>

namespace aimd {

struct StylePreset {
    std::string id;
    std::string name;
    std::string blurb;                 // one-line Korean description
    std::string notes;                 // English description of the level's look, for the AI
    std::vector<std::string> aliases;  // lowercase words matched in the user's text
    Plan plan;
};

std::vector<StylePreset> const& stylePresets();
StylePreset const* findPreset(std::string const& id);

// Color helpers
Rgb parseHex(std::string const& text, Rgb fallback);
std::string toHex(Rgb c);
Rgb mixColor(Rgb a, Rgb b, float t);
Rgb scaleColor(Rgb c, float f);
float lumaOf(Rgb c);
Rgb fromHsv(float hueDeg, float sat, float val);
void toHsv(Rgb c, float& hueDeg, float& sat, float& val);
Rgb rotateHue(Rgb c, float deg);

// Plans
Plan defaultPlan();
Plan applyPreset(StylePreset const& preset, Plan const& base);
// Understands Korean/English keywords without any network access.
// base: the plan to modify (the last design, or the level's current colors).
// fresh: true when nothing has been designed yet in this level.
Plan parseOffline(std::string const& text, Plan const& base, bool fresh);
std::string helpText();
std::string describePlan(Plan const& plan);

char const* genModeName(GenMode mode);
char const* difficultyName(Difficulty difficulty);
char const* motifName(Motif motif);

} // namespace aimd
