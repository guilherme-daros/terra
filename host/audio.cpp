#include "audio.hpp"

#include <algorithm>
#include <cmath>
#include <random>

#include "luakit/error.hpp"

namespace terra {
namespace {

constexpr int k_rate = 44100;
constexpr int k_overlap = 6;
constexpr std::size_t k_max_voices = 128;
constexpr float k_two_pi = 6.28318530718F;

// Calls wave(time, progress) once per sample.
template <typename Wave>
auto render(float duration, Wave wave) -> std::vector<short> {
  if (!(duration > 0.0F && duration <= 10.0F)) throw luakit::Error("sound duration must be between 0 and 10 seconds");
  const int count = static_cast<int>(k_rate * duration);
  std::vector<short> samples(static_cast<std::size_t>(count));
  for (int i = 0; i < count; ++i) {
    const float time = static_cast<float>(i) / k_rate;
    const float progress = static_cast<float>(i) / static_cast<float>(count);
    samples[static_cast<std::size_t>(i)] = static_cast<short>(std::clamp(wave(time, progress), -1.0F, 1.0F) * 32767.0F);
  }
  return samples;
}

}  // namespace

auto Audio::laser(const std::string &name, float from, float to, float duration) -> void {
  add(name, render(duration, [=](float t, float p) {
        return std::sin(k_two_pi * (from + (to - from) * p) * t) * (1.0F - p) * 0.4F;
      }));
}

auto Audio::noise(const std::string &name, float duration) -> void {
  std::mt19937 rng(42);
  std::uniform_real_distribution<float> random(-1.0F, 1.0F);
  add(name, render(duration, [&](float, float p) { return random(rng) * (1.0F - p) * (1.0F - p) * 0.4F; }));
}

auto Audio::tone(const std::string &name, float from, float to, float duration, const std::string &wave) -> void {
  add(name, render(duration, [&](float t, float p) {
        const float f = from + (to - from) * p;
        float v = std::sin(k_two_pi * f * t);
        if (wave == "square") v = v >= 0.0F ? 1.0F : -1.0F;
        if (wave == "saw") v = 2.0F * (t * f - std::floor(0.5F + t * f));
        return v * 0.3F * (1.0F - p);
      }));
}

auto Audio::arpeggio(const std::string &name, const std::vector<float> &notes, float duration) -> void {
  if (notes.empty()) throw luakit::Error("an arpeggio needs at least one note");
  const float each = duration / static_cast<float>(notes.size());
  add(name, render(duration, [&](float t, float p) {
        const auto i = std::min(notes.size() - 1, static_cast<std::size_t>(t / each));
        return std::sin(k_two_pi * notes[i] * t) * (1.0F - p) * 0.3F;
      }));
}

auto Audio::decode(const std::string &name, const std::string &extension, const std::string &bytes) -> void {
  Wave wave = LoadWaveFromMemory(extension.c_str(), reinterpret_cast<const unsigned char *>(bytes.data()),
                                 static_cast<int>(bytes.size()));
  if (wave.data == nullptr) throw luakit::Error("cannot decode sound '" + name + "'");
  if (wave.frameCount > wave.sampleRate * 10) {
    UnloadWave(wave);
    throw luakit::Error("sound '" + name + "' is longer than 10 seconds");
  }
  WaveFormat(&wave, k_rate, 16, 1);
  const auto *data = static_cast<const short *>(wave.data);
  std::vector<short> samples(data, data + wave.frameCount);
  UnloadWave(wave);
  add(name, std::move(samples));
}

auto Audio::add(const std::string &name, std::vector<short> samples) -> void {
  if (!voices_.contains(name) && voices_.size() >= k_max_voices) throw luakit::Error("too many sounds");
  Voice &voice = voices_[name];
  release(voice);
  voice.samples = std::move(samples);
  if (open_) realise(voice);
}

auto Audio::realise(Voice &voice) -> void {
  Wave wave{};
  wave.frameCount = static_cast<unsigned int>(voice.samples.size());
  wave.sampleRate = k_rate;
  wave.sampleSize = 16;
  wave.channels = 1;
  wave.data = voice.samples.data();
  const Sound sound = LoadSoundFromWave(wave);  // copies the samples
  voice.pool = {sound};
  for (int i = 1; i < k_overlap; ++i) voice.pool.push_back(LoadSoundAlias(sound));
  for (const Sound &s : voice.pool) SetSoundVolume(s, 0.4F);
}

auto Audio::release(Voice &voice) -> void {
  if (voice.pool.empty()) return;
  for (std::size_t i = 1; i < voice.pool.size(); ++i) UnloadSoundAlias(voice.pool[i]);
  UnloadSound(voice.pool.front());
  voice.pool.clear();
}

auto Audio::play(const std::string &name) -> void {
  const auto it = voices_.find(name);
  if (it == voices_.end()) throw luakit::Error("no sound called '" + name + "'");
  Voice &voice = it->second;
  if (voice.pool.empty()) return;
  PlaySound(voice.pool[voice.next]);
  voice.next = (voice.next + 1) % voice.pool.size();
}

auto Audio::open() -> void {
  InitAudioDevice();
  if (!IsAudioDeviceReady()) return;  // play on in silence
  open_ = true;
  for (auto &[name, voice] : voices_) realise(voice);
}

auto Audio::close() -> void {
  for (auto &[name, voice] : voices_) release(voice);
  if (open_) CloseAudioDevice();
  open_ = false;
}

}  // namespace terra
