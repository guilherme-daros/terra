#include "api.hpp"

#include <algorithm>
#include <optional>
#include <string>

#include <raylib.h>

#include "luakit/enums.hpp"
#include "luakit/library.hpp"

namespace terra {
enum class Mode { fill, line };
enum class Key { left, right, up, down, space, escape };
}  // namespace terra

template <>
struct luakit::EnumNames<terra::Mode> {
  static constexpr luakit::EnumEntry<terra::Mode> k_values[] = {
      {"fill", terra::Mode::fill},
      {"line", terra::Mode::line},
  };
};

template <>
struct luakit::EnumNames<terra::Key> {
  static constexpr luakit::EnumEntry<terra::Key> k_values[] = {
      {"left", terra::Key::left}, {"right", terra::Key::right}, {"up", terra::Key::up},
      {"down", terra::Key::down}, {"space", terra::Key::space}, {"escape", terra::Key::escape},
  };
};

namespace terra {
namespace {

bool g_quit = false;
Color g_color = WHITE;

// Scripts give colour channels from 0 to 1, as they did under LOVE.
auto channel(float v) -> unsigned char { return static_cast<unsigned char>(std::clamp(v, 0.0F, 1.0F) * 255.0F + 0.5F); }

auto clear(float r, float g, float b) -> void { ClearBackground({channel(r), channel(g), channel(b), 255}); }

auto set_color(float r, float g, float b, std::optional<float> a) -> void {
  g_color = {channel(r), channel(g), channel(b), channel(a.value_or(1.0F))};
}

auto rectangle(Mode mode, float x, float y, float w, float h) -> void {
  if (mode == Mode::fill) {
    DrawRectangleRec({x, y, w, h}, g_color);
  } else {
    DrawRectangleLinesEx({x, y, w, h}, 1.0F, g_color);
  }
}

auto circle(Mode mode, float x, float y, float radius) -> void {
  if (mode == Mode::fill) {
    DrawCircleV({x, y}, radius, g_color);
  } else {
    DrawCircleLinesV({x, y}, radius, g_color);
  }
}

auto print(const std::string &text, int x, int y, int size) -> void { DrawText(text.c_str(), x, y, size, g_color); }

auto raylib_key(Key key) -> int {
  switch (key) {
    case Key::left: return KEY_LEFT;
    case Key::right: return KEY_RIGHT;
    case Key::up: return KEY_UP;
    case Key::down: return KEY_DOWN;
    case Key::space: return KEY_SPACE;
    case Key::escape: return KEY_ESCAPE;
  }
  return KEY_NULL;
}

auto is_down(Key key) -> bool { return IsKeyDown(raylib_key(key)); }

auto quit() -> void { g_quit = true; }

auto open_gfx(luakit::core::State *L) -> int {
  return luakit::Library(L, "gfx")
      .fn<clear>("clear")
      .fn<set_color>("setColor")
      .fn<rectangle>("rectangle")
      .fn<circle>("circle")
      .fn<print>("print")
      .build_module();
}

auto open_input(luakit::core::State *L) -> int { return luakit::Library(L, "input").fn<is_down>("isDown").build_module(); }

auto open_app(luakit::core::State *L) -> int { return luakit::Library(L, "app").fn<quit>("quit").build_module(); }

}  // namespace

auto register_api(luakit::Interpreter &lua) -> void {
  lua.preload({"gfx", open_gfx}).preload({"input", open_input}).preload({"app", open_app});
  lua.script("gfx, input, app = require('gfx'), require('input'), require('app')", "=api");
}

auto quit_requested() -> bool { return g_quit; }

}  // namespace terra
