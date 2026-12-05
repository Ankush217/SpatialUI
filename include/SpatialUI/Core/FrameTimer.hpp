#pragma once

#include <chrono>

namespace spatialui::core {

// Supplies monotonic engine-tick time; simulation never runs from input callbacks.
class FrameTimer final {
public:
  struct Tick final { double elapsedSeconds{}; double deltaSeconds{}; };
  FrameTimer();
  [[nodiscard]] Tick advance() noexcept;
private:
  std::chrono::steady_clock::time_point start_;
  std::chrono::steady_clock::time_point previous_;
};

} // namespace spatialui::core
