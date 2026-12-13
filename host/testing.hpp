#pragma once

#include <functional>

#include "engine.hpp"

namespace terra {

// Runs a test script with no window. The script returns function(t), which is
// run as a coroutine: t.step(n) yields, and the host plays n frames.
//
// With `render` set, every frame is also drawn and t.shot(file) saves one.
using Render = std::function<void(const std::string &screenshot)>;
auto run_test(Engine &engine, const char *path, const Render &render) -> int;

}  // namespace terra
