#pragma once

#include <string>

namespace aimd::platform {

// True where promptText can show a box (Windows). Elsewhere the Korean input button is hidden.
bool hasNativeTextInput();

// Shows a small native text box (with Korean IME support) and blocks until it is closed.
// Returns false when it was cancelled or the platform has no such box.
bool promptText(std::string const& titleUtf8, std::string const& promptUtf8, std::string& outUtf8);

} // namespace aimd::platform
