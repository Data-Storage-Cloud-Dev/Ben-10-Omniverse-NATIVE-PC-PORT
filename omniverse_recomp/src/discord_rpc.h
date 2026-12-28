#pragma once

#include <string>

namespace omniverse {

void StartDiscordRichPresence(const std::string& details, const std::string& state);
void StopDiscordRichPresence();

}  // namespace omniverse
