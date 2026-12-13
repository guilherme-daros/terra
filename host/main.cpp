// terra: a raylib window and frame loop driving a game written in Lua.
//
//   terra                       play
//   terra --test FILE           run a scripted test with no window
//   terra --window --test FILE  the same, drawing every frame
//   terra --frames N            open the window, quit after N frames
//   terra --screenshot FILE     save the last frame of --frames to FILE
//   terra --mods DIR            load mods from DIR instead of the usual places
//   terra --dev                 reload mod folders when their files change
//   terra --emit-defs DIR       write Lua type definitions for mod authors

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include <raylib.h>
#include <rlgl.h>

#include "engine.hpp"
#include "fonts.hpp"
#include "gfx.hpp"
#include "testing.hpp"

namespace {

// A stall (window drag, debugger) must not turn into one huge step.
constexpr float k_max_dt = 0.05F;

struct Options {
  const char *test = nullptr;
  bool window = false;
  int frames = 0;
  const char *screenshot = nullptr;
  std::vector<std::string> mods;
  bool dev = false;
  const char *defs = nullptr;
};

auto parse(int argc, char **argv) -> Options {
  Options options;
  for (int i = 1; i < argc; ++i) {
    const std::string_view flag = argv[i];
    const char *value = i + 1 < argc ? argv[i + 1] : nullptr;
    if (flag == "--window") options.window = true;
    if (flag == "--dev") options.dev = true;
    if (flag == "--emit-defs" && value != nullptr) options.defs = argv[++i];
    if (flag == "--test" && value != nullptr) options.test = argv[++i];
    if (flag == "--frames" && value != nullptr) options.frames = std::atoi(argv[++i]);
    if (flag == "--screenshot" && value != nullptr) options.screenshot = argv[++i];
    if (flag == "--mods" && value != nullptr) options.mods.emplace_back(argv[++i]);
  }
  return options;
}

// The window and everything that needs one; closed even when a script error
// unwinds past it.
class Window {
 public:
  explicit Window(terra::Engine &engine) : engine_(engine) {
    SetTraceLogLevel(LOG_WARNING);
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(static_cast<int>(terra::World::k_width), static_cast<int>(terra::World::k_height), "Cosmic Defender");
    if (!IsWindowReady()) throw luakit::Error("could not open a window");
    SetExitKey(KEY_NULL);  // the game script decides what Escape does
    terra::load_fonts();
    engine_.fx.load();
    engine_.audio.open();
  }
  Window(const Window &) = delete;
  auto operator=(const Window &) -> Window & = delete;
  ~Window() {
    engine_.audio.close();
    terra::unload_images();
    engine_.fx.unload();
    terra::unload_fonts();
    CloseWindow();
  }

  auto render(const std::string &screenshot) -> void {
    BeginDrawing();
    engine_.fx.begin();
    engine_.draw();
    engine_.fx.end(engine_.time);
    engine_.toast();
    if (!screenshot.empty()) {
      rlDrawRenderBatchActive();  // flush pending shapes before reading pixels
      const Image image = LoadImageFromScreen();
      ExportImage(image, screenshot.c_str());
      UnloadImage(image);
    }
    EndDrawing();
  }

 private:
  terra::Engine &engine_;
};

auto run(const Options &options) -> int {
  terra::Engine engine(luakit::Limits{.memory = std::size_t{256} << 20, .instructions = 10'000'000});
  engine.load_game();
  if (options.defs != nullptr) {
    terra::emit_defs(options.defs);
    return 0;
  }
  engine.dev = options.dev;
  engine.load_mods(options.mods.empty() ? terra::Mods::default_directories() : options.mods);

  if (options.test != nullptr) {
    if (!options.window) return terra::run_test(engine, options.test, {});
    Window window(engine);
    return terra::run_test(engine, options.test, [&](const std::string &shot) { window.render(shot); });
  }

  Window window(engine);
  SetTargetFPS(60);
  for (int frame = 1; !WindowShouldClose() && !engine.quit; ++frame) {
    engine.input.poll();
    const auto [x, y] = engine.fx.unwarp(engine.input.mouse_x, engine.input.mouse_y);
    engine.input.mouse_x = x;
    engine.input.mouse_y = y;
    engine.update(std::min(GetFrameTime(), k_max_dt));

    const bool last = options.frames > 0 && frame >= options.frames;
    window.render(last && options.screenshot != nullptr ? options.screenshot : "");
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
