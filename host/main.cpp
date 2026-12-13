// terra: a raylib window and frame loop driving a game written in Lua.
//
//   terra                       play
//   terra --test FILE           run a scripted test with no window
//   terra --frames N            open the window, quit after N frames
//   terra --screenshot FILE     save the last frame of --frames to FILE

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string_view>

#include <raylib.h>
#include <rlgl.h>

#include "engine.hpp"
#include "testing.hpp"

namespace {

// A stall (window drag, debugger) must not turn into one huge step.
constexpr float k_max_dt = 0.05F;

struct Options {
  const char *test = nullptr;
  int frames = 0;
  const char *screenshot = nullptr;
};

auto parse(int argc, char **argv) -> Options {
  Options options;
  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string_view flag = argv[i];
    if (flag == "--test") options.test = argv[i + 1];
    if (flag == "--frames") options.frames = std::atoi(argv[i + 1]);
    if (flag == "--screenshot") options.screenshot = argv[i + 1];
  }
  return options;
}

auto run(const Options &options) -> int {
  terra::Engine engine(luakit::Limits{.memory = std::size_t{256} << 20, .instructions = 10'000'000});
  engine.load_game();
  if (options.test != nullptr) return terra::run_test(engine, options.test);

  SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_VSYNC_HINT);
  InitWindow(static_cast<int>(terra::World::k_width), static_cast<int>(terra::World::k_height), "Cosmic Defender");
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

  for (int frame = 1; !WindowShouldClose() && !engine.quit; ++frame) {
    engine.input.poll();
    engine.update(std::min(GetFrameTime(), k_max_dt));

    const bool last = options.frames > 0 && frame >= options.frames;
    BeginDrawing();
    engine.draw();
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
