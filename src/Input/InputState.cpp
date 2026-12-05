#include "SpatialUI/Input/InputState.hpp"
namespace spatialui::input {
void InputState::begin_tick() noexcept { scrollX_ = 0.0; scrollY_ = 0.0; }
double InputState::pointer_x() const noexcept { return pointerX_; }
double InputState::pointer_y() const noexcept { return pointerY_; }
double InputState::scroll_x() const noexcept { return scrollX_; }
double InputState::scroll_y() const noexcept { return scrollY_; }
bool InputState::key_down(const std::size_t key) const noexcept { return key < keyCount && keys_.test(key); }
bool InputState::mouse_button_down(const std::size_t button) const noexcept { return button < mouseButtonCount && mouseButtons_[button]; }
void InputState::set_pointer(const double x, const double y) noexcept { pointerX_ = x; pointerY_ = y; }
void InputState::add_scroll(const double x, const double y) noexcept { scrollX_ += x; scrollY_ += y; }
void InputState::set_key(const std::size_t key, const bool down) noexcept { if (key < keyCount) keys_.set(key, down); }
void InputState::set_mouse_button(const std::size_t button, const bool down) noexcept { if (button < mouseButtonCount) mouseButtons_[button] = down; }
} // namespace spatialui::input
