#pragma once

#include "engine.hpp"

namespace terra {

// Runs a test script with no window. The script returns function(t), which is
// run as a coroutine: t.step(n) yields, and the host plays n frames.
auto run_test(Engine &engine, const char *path) -> int;

}  // namespace terra
