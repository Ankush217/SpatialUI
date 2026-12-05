#pragma once
#include <array>
#include <bitset>

namespace spatialui::input {

// Snapshot of hardware state consumed only at the next engine tick.
class InputState final {
public:
  static constexpr std::size_t keyCount = 512;
  static constexpr std::size_t mouseButtonCount = 8;
  void begin_tick() noexcept;
  [[nodiscard]] double pointer_x() const noexcept;
  [[nodiscard]] double pointer_y() const noexcept;
  [[nodiscard]] double scroll_x() const noexcept;
  [[nodiscard]] double scroll_y() const noexcept;
  [[nodiscard]] bool key_down(std::size_t key) const noexcept;
  [[nodiscard]] bool mouse_button_down(std::size_t button) const noexcept;
  // Platform adapters populate state but never dispatch UI behavior.
  void set_pointer(double x, double y) noexcept;
  void add_scroll(double x, double y) noexcept;
  void set_key(std::size_t key, bool down) noexcept;
  void set_mouse_button(std::size_t button, bool down) noexcept;
private:
  double pointerX_{}; double pointerY_{}; double scrollX_{}; double scrollY_{};
  std::bitset<keyCount> keys_;
  std::array<bool, mouseButtonCount> mouseButtons_{};
};

} // namespace spatialui::input
