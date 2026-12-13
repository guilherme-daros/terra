#include "mods.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>

#include <physfs.h>

#include "engine.hpp"

namespace terra {
namespace {

constexpr int k_api = 1;
constexpr PHYSFS_sint64 k_max_file = 8 << 20;

// Builds the API a mod sees. Each mod gets its own copies of the tables, so
// that overwriting gfx.circle, say, affects only that mod.
constexpr const char *k_furnish = R"lua(
local api = {
    gfx = { "setColor", "setLineWidth", "line", "rectangle", "circle", "ellipse", "polygon", "push", "pop",
            "translate", "rotate", "scale", "print", "printf", "icon", "image", "draw" },
    world = { "spawn", "player", "list", "count" },
    game = { "enemy", "bullet", "weapon", "ship", "powerup", "wave" },
    input = { "isDown", "mouseDown", "mousePosition" },
    audio = { "laser", "noise", "tone", "arpeggio", "load", "play" },
    particles = { "emit" },
    app = { "time" },
}
local globals = _G
return function(env)
    for module, names in pairs(api) do
        local copy = {}
        for _, name in ipairs(names) do
            copy[name] = globals[module][name]
        end
        env[module] = copy
    end
    env.include = globals.include_mod
end
)lua";

auto valid_id(const std::string &id) -> bool {
  return !id.empty() && id.size() <= 32 && id != "base" &&
         std::all_of(id.begin(), id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

}  // namespace

Mods::Mods(Engine &engine) : engine_(engine) {
  if (PHYSFS_init(nullptr) == 0) throw luakit::Error("cannot start PhysFS");
}

Mods::~Mods() { PHYSFS_deinit(); }

auto Mods::default_directories() -> std::vector<std::string> {
  std::vector<std::string> directories{std::string(PHYSFS_getBaseDir()) + "mods"};
  if (const char *user = PHYSFS_getPrefDir("terra", "CosmicDefender")) {
    directories.push_back(std::string(user) + "mods");
  }
  return directories;
}

auto Mods::load(const std::vector<std::string> &directories) -> void {
  namespace fs = std::filesystem;
  // Built here rather than in the constructor: the API has to be registered.
  furnish_ = engine_.lua.eval<luakit::Function>(k_furnish, "=furnish");
  for (const auto &directory : directories) {
    std::error_code error;
    std::vector<fs::path> entries;
    for (const auto &entry : fs::directory_iterator(fs::path(std::u8string(directory.begin(), directory.end())), error)) {
      if (entry.is_directory(error) || entry.path().extension() == ".zip") entries.push_back(entry.path());
    }
    std::sort(entries.begin(), entries.end());
    for (const auto &path : entries) {
      const auto source = path.u8string();
      open(std::string(source.begin(), source.end()), "/mods/" + std::to_string(mounts_++));
    }
  }
}

auto Mods::open(const std::string &source, const std::string &mount) -> void {
  ModInfo mod;
  mod.source = source;
  mod.mount = mount;
  mod.name = std::filesystem::path(source).filename().string();
  try {
    if (PHYSFS_mount(source.c_str(), mount.c_str(), 1) == 0) {
      throw luakit::Error(std::string("cannot open: ") + PHYSFS_getErrorByCode(PHYSFS_getLastErrorCode()));
    }
    // The manifest is data: it runs with an empty environment.
    const std::string manifest = "local _ENV = {} " + read_from(mount, "mod.lua");
    const auto table = engine_.lua.eval<luakit::Table>(manifest, ("@" + mod.name + "/mod.lua").c_str());
    const auto id = table.get<std::string>("id");
    if (!valid_id(id)) throw luakit::Error("mod id must be 1-32 characters of a-z, 0-9 and _");
    if (find(id) != nullptr) throw luakit::Error("another mod already uses the id '" + id + "'");
    if (table.get<int>("api") != k_api) throw luakit::Error("written for a different version of the mod API");
    mod.id = id;
    mod.name = table.get_or<std::string>("name", id);
    mod.version = table.get_or<std::string>("version", "?");
  } catch (const luakit::Error &error) {
    mod.error = error.what();
    std::fprintf(stderr, "terra: mod %s not loaded: %s\n", mod.source.c_str(), error.what());
    mods_.push_back(std::move(mod));
    return;
  }
  mods_.push_back(std::move(mod));
  start(mods_.back());
}

auto Mods::start(ModInfo &mod) -> void {
  const std::string id = mod.id;
  loading_ = true;
  engine_.world.set_current_mod(id);
  try {
    auto env = engine_.lua.make_env({"assert", "error", "ipairs", "pairs", "next", "select", "tonumber", "tostring",
                                     "type", "pcall", "xpcall", "rawequal", "rawlen", "rawget", "rawset",
                                     "setmetatable", "print", "math", "string", "table", "coroutine", "utf8"});
    furnish_.call<void>(env);
    environments_.insert_or_assign(id, std::move(env));
    include("main.lua");
    std::fprintf(stderr, "terra: loaded mod %s %s\n", id.c_str(), find(id)->version.c_str());
  } catch (const luakit::Error &error) {
    disable(id, error.what());
  }
  engine_.world.set_current_mod({});
  loading_ = false;
}

auto Mods::find(const std::string &id) -> ModInfo * {
  for (auto &mod : mods_) {
    if (mod.id == id) return &mod;
  }
  return nullptr;
}

auto Mods::disable(const std::string &id, const std::string &reason) -> void {
  ModInfo *mod = find(id);
  if (mod == nullptr || !mod->error.empty()) return;
  mod->error = reason;
  engine_.world.remove_mod(id);
  environments_.erase(id);
  engine_.lua.gc().collect();
  std::fprintf(stderr, "terra: mod %s switched off: %s\n", id.c_str(), reason.c_str());
}

auto Mods::read_from(const std::string &mount, std::string_view path) const -> std::string {
  // PhysFS refuses "..", drive letters and symlinks, so this cannot leave the mod.
  const std::string full = mount + "/" + std::string(path);
  const std::unique_ptr<PHYSFS_File, int (*)(PHYSFS_File *)> file(PHYSFS_openRead(full.c_str()), PHYSFS_close);
  if (!file) throw luakit::Error("cannot read " + std::string(path));
  const PHYSFS_sint64 length = PHYSFS_fileLength(file.get());
  if (length < 0 || length > k_max_file) throw luakit::Error(std::string(path) + " is too large");
  std::string bytes(static_cast<std::size_t>(length), '\0');
  if (PHYSFS_readBytes(file.get(), bytes.data(), static_cast<PHYSFS_uint64>(length)) != length) {
    throw luakit::Error("cannot read " + std::string(path));
  }
  return bytes;
}

auto Mods::read(std::string_view path) const -> std::string {
  const std::string &current = engine_.world.current_mod();
  for (const auto &mod : mods_) {
    if (mod.id == current) return read_from(mod.mount, path);
  }
  throw luakit::Error("only a mod can read mod files");
}

auto Mods::include(const std::string &path) -> void {
  const std::string current = engine_.world.current_mod();
  const auto env = environments_.find(current);
  if (env == environments_.end()) throw luakit::Error("only a mod can include mod files");
  const std::string code = read(path);
  engine_.lua.script_in(env->second, code, ("@" + current + "/" + path).c_str());
}

}  // namespace terra
