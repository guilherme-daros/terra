#pragma once

#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "luakit/callback.hpp"
#include "luakit/table.hpp"

namespace terra {

class Engine;

struct ModInfo {
  std::string id;
  std::string name;
  std::string version;
  std::string source;  // the folder or zip it came from
  std::string mount;   // where PhysFS has it
  std::string error;   // why it was switched off; empty while it runs
  std::string stamp;   // of a folder's files, to notice edits
};

// Finds mods, runs each in its own sandbox, and switches off the ones that
// fail. A mod is a folder or a zip holding mod.lua and main.lua.
class Mods {
 public:
  explicit Mods(Engine &engine);
  ~Mods();
  Mods(const Mods &) = delete;
  auto operator=(const Mods &) -> Mods & = delete;

  auto load(const std::vector<std::string> &directories) -> void;
  // The directories searched when none are named on the command line.
  static auto default_directories() -> std::vector<std::string>;

  auto list() const -> const std::vector<ModInfo> & { return mods_; }
  auto loading() const -> bool { return loading_; }
  auto disable(const std::string &id, const std::string &reason) -> void;
  // Runs again every folder mod whose files changed. Zips are not watched.
  auto reload_changed() -> void;

  // A file of the current mod, by a path relative to its root.
  auto read(std::string_view path) const -> std::string;
  // Runs another of the current mod's scripts in its sandbox.
  auto include(const std::string &path) -> void;

 private:
  auto open(const std::string &source, const std::string &mount) -> void;
  auto start(ModInfo &mod) -> void;
  static auto stamp_of(const std::string &folder) -> std::string;
  auto find(const std::string &id) -> ModInfo *;
  auto read_from(const std::string &mount, std::string_view path) const -> std::string;

  Engine &engine_;
  std::vector<ModInfo> mods_;
  std::map<std::string, luakit::Table> environments_;
  luakit::Function furnish_;  // adds the game's API to a fresh sandbox
  bool loading_ = false;
  int mounts_ = 0;
};

}  // namespace terra
