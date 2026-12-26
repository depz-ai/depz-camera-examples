// What the C++ examples share: the command line and the source (a camera or a
// recording).
#pragma once

#include <depz/depz.hpp>

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <tuple>
#include <utility>

#ifndef DEPZ_EXAMPLES_SAMPLE
#define DEPZ_EXAMPLES_SAMPLE "data/sample_stereo.mkv"
#endif

namespace examples {

// The Lite Any Stereo V2 model and variant for this device class (0.3.0 has no default
// model), from the SoC names in /proc/device-tree/compatible (none on a PC): M 640x384
// (lite-any-stereo-m) on RK3588 / RK3582 / RK3576, S 320x192 on RK3568 / RK3566 / RK3562,
// on a Raspberry Pi and on a VENTUNO Q, S 640x384 on a PC.
inline std::pair<std::string, std::string> device_model() {
  std::ifstream f("/proc/device-tree/compatible", std::ios::binary);
  std::string soc((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  auto has = [&](const char *s) { return soc.find(s) != std::string::npos; };
  if (has("rk3588") || has("rk3582") || has("rk3576")) return {"lite-any-stereo-m", "v2-m-640x384"};
  if (has("rk3568") || has("rk3566") || has("rk3562") || has("raspberrypi") || has("arduino,monza"))
    return {"lite-any-stereo", "v2-s-320x192"};
  return {"lite-any-stereo", "v2-s-640x384"};
}

struct Args {
  std::optional<std::string> camera;  // set: a live camera ("" = the first usable one)
  std::string recording = DEPZ_EXAMPLES_SAMPLE;
  int frames = 10;
  std::string model, variant, engine;  // no --model: device_model()
  std::string positional;
  bool ok = true;
};

inline Args parse(int argc, char **argv, int frames = 10) {
  Args a;
  a.frames = frames;
  for (int i = 1; i < argc; i++) {
    std::string k = argv[i];
    auto value = [&]() -> std::string { return i + 1 < argc ? argv[++i] : (a.ok = false, ""); };
    if (k == "--camera")
      a.camera = (i + 1 < argc && argv[i + 1][0] != '-') ? argv[++i] : "";
    else if (k == "--recording")
      a.recording = value();
    else if (k == "--frames")
      a.frames = std::atoi(value().c_str());
    else if (k == "--model")
      a.model = value();
    else if (k == "--variant")
      a.variant = value();
    else if (k == "--engine")
      a.engine = value();
    else if (k[0] != '-' && a.positional.empty())
      a.positional = k;
    else
      a.ok = false;
  }
  if (a.model.empty()) std::tie(a.model, a.variant) = device_model();
  if (a.variant.empty()) a.ok = false;  // --model needs --variant
  return a;
}

// A live camera, or the recording with every frame as fast as it is read.
inline depz::Source open_source(const depz::Context &ctx, const Args &a) {
  if (a.camera) return depz::find_camera(ctx, *a.camera).source();  // "" = the first usable one
  depz::ReplayOptions ro = depz::replay_options();
  ro.replay_mode = DEPZ_REPLAY_EVERY_FRAME;
  ro.pace_playback = DEPZ_SWITCH_OFF;
  return depz::mkv_source(ctx, a.recording, &ro);
}

}  // namespace examples
