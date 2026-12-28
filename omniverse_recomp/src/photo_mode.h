#pragma once

#include <filesystem>

struct ImGuiIO;

namespace omniverse {

void ConfigurePhotoMode(const std::filesystem::path& screenshots_dir);
bool IsPhotoModeActive();
void DrawPhotoModeOverlay(ImGuiIO& io);

}  // namespace omniverse
