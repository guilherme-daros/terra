#pragma once

#include <string>

#include "luakit/interpreter.hpp"

namespace terra {

// The `gfx` module: 2D drawing with names close to love.graphics.
auto open_gfx(luakit::core::State *L) -> int;

// Drawing functions raise unless this is on: there is no surface otherwise.
auto set_drawing(bool drawing) -> void;

// Scripts may not pop below the floor the engine sets around their hooks.
auto transform_depth() -> int;
auto set_transform_floor(int depth) -> void;
auto unwind_transforms(int depth) -> void;

// Images a script loaded; textures are made on first draw.
auto add_image(const std::string &key, const std::string &extension, std::string bytes) -> int;
auto unload_images() -> void;

}  // namespace terra
