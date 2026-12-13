#include "input.hpp"

#include <utility>

#include <raylib.h>

namespace terra {
namespace {

constexpr std::pair<Key, int> k_keys[] = {
    {Key::w, KEY_W},         {Key::a, KEY_A},       {Key::s, KEY_S},         {Key::d, KEY_D},
    {Key::p, KEY_P},         {Key::m, KEY_M},       {Key::q, KEY_Q},         {Key::r, KEY_R},
    {Key::c, KEY_C},         {Key::up, KEY_UP},     {Key::down, KEY_DOWN},   {Key::left, KEY_LEFT},
    {Key::right, KEY_RIGHT}, {Key::space, KEY_SPACE}, {Key::enter, KEY_ENTER}, {Key::escape, KEY_ESCAPE},
    {Key::one, KEY_ONE},     {Key::two, KEY_TWO},   {Key::three, KEY_THREE}, {Key::four, KEY_FOUR},
    {Key::f1, KEY_F1},       {Key::f2, KEY_F2},     {Key::f3, KEY_F3},       {Key::f4, KEY_F4},
};

}  // namespace

auto Input::poll() -> void {
  down.clear();
  pressed.clear();
  for (const auto &[key, code] : k_keys) {
    if (IsKeyDown(code)) down.insert(key);
    if (IsKeyPressed(code)) pressed.push_back(key);
  }
  mouse_down = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
  mouse_pressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
  mouse_x = static_cast<float>(GetMouseX());
  mouse_y = static_cast<float>(GetMouseY());
}

}  // namespace terra
