#pragma once

#include <string>

#include <raylib.h>

#include "luakit/enums.hpp"

namespace terra {

enum class FontId { small, medium, regular, bold, large, title };

auto load_fonts() -> void;
auto unload_fonts() -> void;

// The height of one line, which is also the size raylib is asked to draw at.
auto line_height(FontId id) -> float;
auto draw_text(FontId id, const std::string &text, float x, float y, Color color) -> void;
auto text_width(FontId id, const std::string &text) -> float;
// Draws a single glyph with its visible pixels centred on (x, y).
auto draw_glyph(FontId id, const std::string &glyph, float x, float y, Color color) -> void;

}  // namespace terra

template <>
struct luakit::EnumNames<terra::FontId> {
  static constexpr luakit::EnumEntry<terra::FontId> k_values[] = {
      {"small", terra::FontId::small},     {"medium", terra::FontId::medium}, {"regular", terra::FontId::regular},
      {"bold", terra::FontId::bold},       {"large", terra::FontId::large},   {"title", terra::FontId::title},
  };
};
