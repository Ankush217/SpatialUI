#include "SpatialUI/Core/FrameTimer.hpp"
#include <algorithm>

namespace spatialui::core {
FrameTimer::FrameTimer() : start_(std::chrono::steady_clock::now()), previous_(start_) {}
FrameTimer::Tick FrameTimer::advance() noexcept {
  const auto now = std::chrono::steady_clock::now();
  const auto elapsed = std::chrono::duration<double>(now - start_).count();
  const auto delta = std::chrono::duration<double>(now - previous_).count();
  previous_ = now;
  return {.elapsedSeconds = elapsed, .deltaSeconds = std::min(delta, 0.25)};
}
} // namespace spatialui::core
