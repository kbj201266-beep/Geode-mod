#pragma once

#include <Geode/Geode.hpp>
#include <Geode/utils/web.hpp>

#include "Plan.hpp"

#include <string>

namespace aimd {

class DesignSession;

struct AIResult {
    bool ok = false;
    Plan plan;
    std::string error;  // Korean, shown in the chat
};

// True when "Use Claude AI" is on and an API key is set.
bool aiEnabled();
std::string aiModelName();

// Sends one chat message (plus the level facts and the current plan) to the Claude API.
geode::utils::web::WebFuture askClaude(std::string const& request, DesignSession& session);

// Turns the HTTP response into a plan, or into an error message.
AIResult parseClaudeResponse(geode::utils::web::WebResponse& response, Plan const& base);

} // namespace aimd
