#pragma once

#include "luakit/interpreter.hpp"

namespace terra {

// The `gfx` module: 2D drawing with names close to love.graphics.
auto open_gfx(luakit::core::State *L) -> int;

}  // namespace terra
