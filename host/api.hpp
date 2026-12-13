#pragma once

#include "luakit/interpreter.hpp"

namespace terra {

// Adds the engine's Lua globals: gfx, input and app.
auto register_api(luakit::Interpreter &lua) -> void;

// True once a script has called app.quit().
auto quit_requested() -> bool;

}  // namespace terra
