#include "fonts.hpp"

#include <array>
#include <vector>

#include "font_bold_ttf.h"
#include "font_regular_ttf.h"

namespace terra {
namespace {

struct Style {
  float size;  // point size, as the LOVE version had it
  bool bold;
};
constexpr std::array<Style, 6> k_styles{{{12, false}, {14, false}, {16, false}, {16, true}, {22, true}, {36, true}}};

// JetBrains Mono's ascender to descender is 1.32 times its em, and raylib sizes
// text by the former where LOVE used the latter.
constexpr float k_line = 1.32F;
constexpr float k_super = 2.0F;

std::array<Font, 6> g_fonts{};

auto style(FontId id) -> const Style & { return k_styles[static_cast<std::size_t>(id)]; }
auto font(FontId id) -> const Font & { return g_fonts[static_cast<std::size_t>(id)]; }

}  // namespace

auto load_fonts() -> void {
  std::vector<int> glyphs;
  for (int c = 32; c < 127; ++c) glyphs.push_back(c);
  // Bullet and the Nerd Font icons the interface uses.
  for (int c : {0x2022, 0xF004, 0xF140B, 0xF132, 0xF04CE, 0xF030C, 0xF037D, 0xF04C5, 0xEC19, 0xF03E4, 0xF05FC}) {
    glyphs.push_back(c);
  }
  for (std::size_t i = 0; i < k_styles.size(); ++i) {
    const Style &s = k_styles[i];
    g_fonts[i] = LoadFontFromMemory(".ttf", s.bold ? font_bold_ttf : font_regular_ttf,
                                    s.bold ? font_bold_ttf_size : font_regular_ttf_size,
                                    static_cast<int>(s.size * k_line * k_super), glyphs.data(),
                                    static_cast<int>(glyphs.size()));
    SetTextureFilter(g_fonts[i].texture, TEXTURE_FILTER_BILINEAR);
  }
}

auto unload_fonts() -> void {
  for (const Font &f : g_fonts) UnloadFont(f);
}

auto line_height(FontId id) -> float { return style(id).size * k_line; }

auto draw_text(FontId id, const std::string &text, float x, float y, Color color) -> void {
  DrawTextEx(font(id), text.c_str(), {x, y}, line_height(id), 0.0F, color);
}

auto text_width(FontId id, const std::string &text) -> float {
  return MeasureTextEx(font(id), text.c_str(), line_height(id), 0.0F).x;
}

auto draw_glyph(FontId id, const std::string &glyph, float x, float y, Color color) -> void {
  int bytes = 0;
  const int code = GetCodepoint(glyph.c_str(), &bytes);
  const Font &f = font(id);
  if (f.glyphCount == 0) return;
  const int index = GetGlyphIndex(f, code);
  const float scale = line_height(id) / static_cast<float>(f.baseSize);
  const Rectangle box = f.recs[index];
  const GlyphInfo &info = f.glyphs[index];
  const float left = x - (static_cast<float>(info.offsetX) + box.width / 2.0F) * scale;
  const float top = y - (static_cast<float>(info.offsetY) + box.height / 2.0F) * scale;
  DrawTextCodepoint(f, code, {left, top}, line_height(id), color);
}

}  // namespace terra
