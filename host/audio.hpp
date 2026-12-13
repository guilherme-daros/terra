#pragma once

#include <map>
#include <string>
#include <vector>

#include <raylib.h>

namespace terra {

// Sounds are synthesised from a few parameters, so the game ships no audio
// files. Without an audio device (tests) they are generated but never played.
class Audio {
 public:
  auto laser(const std::string &name, float from, float to, float duration) -> void;
  auto noise(const std::string &name, float duration) -> void;
  auto tone(const std::string &name, float from, float to, float duration, const std::string &wave) -> void;
  auto arpeggio(const std::string &name, const std::vector<float> &notes, float duration) -> void;
  auto play(const std::string &name) -> void;
  // A sound from a .wav or .ogg file already in memory.
  auto decode(const std::string &name, const std::string &extension, const std::string &bytes) -> void;
  auto has(const std::string &name) const -> bool { return voices_.contains(name); }

  auto open() -> void;
  auto close() -> void;

 private:
  struct Voice {
    std::vector<short> samples;
    std::vector<Sound> pool;  // the sound and its aliases, so plays can overlap
    std::size_t next = 0;
  };

  auto add(const std::string &name, std::vector<short> samples) -> void;
  auto realise(Voice &voice) -> void;
  auto release(Voice &voice) -> void;

  std::map<std::string, Voice> voices_;
  bool open_ = false;
};

}  // namespace terra
