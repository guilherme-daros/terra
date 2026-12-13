#include "testing.hpp"

#include <cstdio>
#include <string>

#include "luakit/coroutine.hpp"
#include "luakit/function.hpp"
#include "luakit/library.hpp"

namespace terra {
namespace {

Engine *g_engine = nullptr;
std::string g_shot;

auto shot(const std::string &path) -> void { g_shot = path; }  // taken on the next frame

auto step(int frames) -> int { return frames; }  // yields to run_test
auto hold(Key key, bool down) -> void {
  if (down) {
    g_engine->input.down.insert(key);
  } else {
    g_engine->input.down.erase(key);
  }
}
auto press(Key key) -> void { g_engine->input.pressed.push_back(key); }
auto click() -> void { g_engine->input.mouse_pressed = true; }
auto aim(float x, float y) -> void {
  g_engine->input.mouse_x = x;
  g_engine->input.mouse_y = y;
}

auto open_test(luakit::core::State *L) -> int {
  return luakit::Library(L)
      .yielding_fn<step>("step")
      .fn<hold>("hold")
      .fn<press>("press")
      .fn<click>("click")
      .fn<aim>("aim")
      .fn<shot>("shot")
      .build_module();
}

}  // namespace

auto run_test(Engine &engine, const char *path, const Render &render) -> int {
  g_engine = &engine;
  engine.lua.preload({"test", open_test});
  engine.lua.script("test = require('test')", "=test");

  engine.lua.eval_file<luakit::Function>(path).push(engine.lua.raw());
  auto script = luakit::Coroutine::from_stack(engine.lua.raw(), -1);
  luakit::core::pop(engine.lua.raw(), 1);

  auto frames = script.resume<int>(engine.lua.globals().get<luakit::Table>("test"));
  while (frames) {
    for (int i = 0; i < *frames; ++i) {
      engine.update(1.0F / 60.0F);
      if (render) {
        render(g_shot);
        g_shot.clear();
      }
      engine.input.pressed.clear();
      engine.input.mouse_pressed = false;
    }
    frames = script.resume<int>();
  }
  std::printf("ok %s\n", path);
  return 0;
}

}  // namespace terra
