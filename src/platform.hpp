#pragma once

#include <string>

namespace aimd::platform {

// Shows a small native text box (with Korean IME support) and blocks until it is closed.
// Returns false when it was cancelled or the platform has no such box.
bool promptText(std::string const& titleUtf8, std::string const& promptUtf8, std::string& outUtf8);

} // namespace aimd::platform
