// terra: a raylib window and frame loop driving a game written in Lua.
//
//   terra                       play
//   terra --headless N          run N updates with no window, for CI
//   terra --frames N            open the window, quit after N frames
//   terra --screenshot FILE     save the last frame of --frames to FILE

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string_view>

#include <raylib.h>
#include <rlgl.h>

#include "api.hpp"
#include "game_scripts.hpp"
#include "luakit/callback.hpp"
#include "luakit/table.hpp"

namespace {

constexpr int k_width = 800;
constexpr int k_height = 600;
// A stall (window drag, debugger) must not turn into one huge step.
constexpr float k_max_dt = 0.05F;

struct Options {
  int headless = 0;
  int frames = 0;
  const char *screenshot = nullptr;
};

auto parse(int argc, char **argv) -> Options {
  Options options;
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string_view flag = argv[i];
    if (flag == "--headless") options.headless = std::atoi(argv[i + 1]);
    if (flag == "--frames") options.frames = std::atoi(argv[i + 1]);
    if (flag == "--screenshot") options.screenshot = argv[i + 1];
  }
  return options;
}

auto run(const Options &options) -> int {
  luakit::Interpreter lua(luakit::Limits{.memory = std::size_t{256} << 20, .instructions = 50'000'000});
  lua.openlibs();
  terra::register_api(lua);

  const auto game = lua.load<luakit::Table>(luakit::game::script("game/main.lua"));
  const auto update = game.get<luakit::Function>("update");
  const auto draw = game.get<luakit::Function>("draw");

  if (options.headless > 0) {
    for (int i = 0; i < options.headless && !terra::quit_requested(); ++i) update.call<void>(1.0F / 60.0F);
    return 0;
  }

  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
  InitWindow(k_width, k_height, "Cosmic Defender");
  if (!IsWindowReady()) {
    std::fputs("terra: could not open a window\n", stderr);
    return 1;
  }
  SetExitKey(KEY_NULL);  // the game script decides what Escape does
  SetTargetFPS(60);

  // Closes the window even when a script error unwinds past this point.
  struct Window {
    ~Window() { CloseWindow(); }
  } window;

  for (int frame = 1; !WindowShouldClose() && !terra::quit_requested(); ++frame) {
    update.call<void>(std::min(GetFrameTime(), k_max_dt));

    const bool last = options.frames > 0 && frame >= options.frames;
    BeginDrawing();
    draw.call<void>();
    if (last && options.screenshot != nullptr) {
      rlDrawRenderBatchActive();  // flush pending shapes before reading pixels
      const Image image = LoadImageFromScreen();
      ExportImage(image, options.screenshot);
      UnloadImage(image);
    }
    EndDrawing();
    if (last) break;
  }
  return 0;
}

}  // namespace

auto main(int argc, char **argv) -> int {
  try {
    return run(parse(argc, argv));
  } catch (const luakit::Error &error) {
    std::fprintf(stderr, "terra: %s\n", error.what());
    return 1;
  }
}
