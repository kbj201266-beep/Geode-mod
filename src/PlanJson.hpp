#pragma once

#include "Plan.hpp"

#include <matjson.hpp>

namespace aimd {

char const* actionName(Action action);
char const* glowName(GlowMode glow);

// The same shape Claude answers with. includeInternal adds fields that only the
// mod uses when it saves a plan (they are not part of the AI schema).
matjson::Value planToJson(Plan const& plan, bool includeInternal = false);

// Reads a plan; missing or invalid fields keep the value from `base`.
Plan planFromJson(matjson::Value const& json, Plan const& base);

} // namespace aimd
