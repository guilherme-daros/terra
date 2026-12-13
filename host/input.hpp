#pragma once

#include <set>
#include <vector>

#include "luakit/enums.hpp"

namespace terra {

enum class Key { w, a, s, d, p, m, q, r, c, up, down, left, right, space, enter, escape, one, two, three, four, f1, f2, f3, f4 };

// Keyboard and mouse for this frame. Tests fill it in by hand; the window loop
// fills it from raylib.
struct Input {
  std::set<Key> down;
  std::vector<Key> pressed;
  bool mouse_down = false;
  bool mouse_pressed = false;
  float mouse_x = 400.0F;
  float mouse_y = 100.0F;

  auto poll() -> void;  // reads the window
};

}  // namespace terra

template <>
struct luakit::EnumNames<terra::Key> {
  static constexpr luakit::EnumEntry<terra::Key> k_values[] = {
      {"w", terra::Key::w},         {"a", terra::Key::a},           {"s", terra::Key::s},
      {"d", terra::Key::d},         {"p", terra::Key::p},           {"m", terra::Key::m},
      {"q", terra::Key::q},         {"r", terra::Key::r},           {"c", terra::Key::c},
      {"up", terra::Key::up},       {"down", terra::Key::down},     {"left", terra::Key::left},
      {"right", terra::Key::right}, {"space", terra::Key::space},   {"return", terra::Key::enter},
      {"escape", terra::Key::escape}, {"1", terra::Key::one},       {"2", terra::Key::two},
      {"3", terra::Key::three},     {"4", terra::Key::four},        {"f1", terra::Key::f1},
      {"f2", terra::Key::f2},       {"f3", terra::Key::f3},         {"f4", terra::Key::f4},
  };
};
