#pragma once

#include <atomic>
#include <mutex>

#include "app_config.h"

namespace omniverse::gameplay {

inline std::mutex g_colors_mutex;
inline CustomColorsConfig g_colors{};
inline std::atomic<bool> g_colors_enabled{false};

inline void SetCustomColors(const CustomColorsConfig& cfg) {
  std::lock_guard<std::mutex> lk(g_colors_mutex);
  g_colors = cfg;
  g_colors_enabled.store(cfg.enabled, std::memory_order_release);
}

inline bool IsCustomColorsEnabled() {
  return g_colors_enabled.load(std::memory_order_acquire);
}

inline CustomColorsConfig GetCustomColors() {
  std::lock_guard<std::mutex> lk(g_colors_mutex);
  return g_colors;
}

}  // namespace omniverse::gameplay
