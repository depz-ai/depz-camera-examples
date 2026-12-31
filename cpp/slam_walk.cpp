// SLAM: where the camera is, the path it took and a map of the place. Prints the
// camera's position and how many pictures were left out.
//
//   slam_walk_cpp [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]
//
// SLAM is a library of its own, libdepz_slam: depz-slam-native-<version>-<platform> of
// the SDK's release, unpacked over the SDK's archive (c/README.md). Its interface is C
// (depz/slam.h); the class Slam below is all a C++ program needs around it.
//
// On a computer that is too slow for the camera SLAM leaves pictures out, and the path
// suffers from it. A live walk therefore prints the share of the last 5 seconds. What
// helps: a lower frame rate, closing other programs. A recording is read frame by
// frame here, so nothing is left out, however slow the computer.
//
// Prints "<n> pose(s)" last and fails when it got none.
#include <depz/slam.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <memory>
#include <string>
#include <thread>
#include <utility>

#include "common.hpp"

namespace {

using Status = depz_slam_session_status_t;

void check(depz_status s) {
  if (s != DEPZ_OK) throw depz::DepzError::last(s);
}

class Slam {
 public:
  // map: a saved map to go on in; "": a new one
  Slam(const depz::Source &source, const std::string &map) {
    depz_slam_session_options_t o;
    depz_slam_session_options_init(&o);
    if (!map.empty()) o.map_path = map.c_str();
    depz_slam_session *s = nullptr;
    check(depz_slam_session_create(source.get(), &o, &s));
    session_.reset(s);
  }
  void feed(const depz::Frame &raw) { check(depz_slam_session_feed(session_.get(), raw.get())); }
  Status status() const {
    Status s{};
    s.struct_size = sizeof s;
    check(depz_slam_session_status(session_.get(), &s));
    return s;
  }
  // Ends the walk; the path and the map stay readable. Throws what ended it by itself.
  void stop() {
    check(depz_slam_session_stop(session_.get()));
    check(depz_slam_session_check(session_.get()));
  }
  void save_map(const std::string &path) { check(depz_slam_session_save_map(session_.get(), path.c_str())); }

 private:
  struct Release {
    void operator()(depz_slam_session *s) const { depz_slam_session_release(s); }
  };
  std::unique_ptr<depz_slam_session, Release> session_;
};

// camera_from_world takes a point of the world into the camera's axes, so the camera is
// at -R^T t: x right, y down, z forward.
void tell(const Status &s, long long skipped, long long total) {
  static const char *const names[] = {"waiting", "looking", "tracking", "lost", "no_depth", "stopped", "failed"};
  const double *m = s.camera_from_world;
  auto at = [m](int k) { return -(m[k] * m[3] + m[4 + k] * m[7] + m[8 + k] * m[11]); };
  std::printf("%s: x %.2f y %.2f z %.2f m, left out %lld of the last %lld pictures\n",
              s.state >= 0 && s.state < 7 ? names[s.state] : "?", at(0), at(1), at(2), skipped, total);
}

// The source hands its frames over by itself; ask for the status as often as you like.
void walk_live(const Slam &slam, double seconds) {
  std::deque<std::pair<long long, long long>> counts;  // (taken, skipped) every half second
  const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double>(seconds);
  while (std::chrono::steady_clock::now() < end) {
    std::this_thread::sleep_for(std::chrono::milliseconds(500));
    const Status s = slam.status();
    if (s.state == DEPZ_SLAM_FAILED) return;
    counts.emplace_back(s.frames_taken, s.frames_skipped);
    if (counts.size() > 11) counts.pop_front();  // 5 seconds
    const long long skipped = counts.back().second - counts.front().second;
    tell(s, skipped, counts.back().first - counts.front().first + skipped);
  }
}

void walk_recording(Slam &slam, depz::Source &source) {
  for (long long n = 1;; n++) {
    depz::Frame raw;
    try {
      raw = source.grab(-1);
    } catch (const depz::DepzError &e) {
      if (e.code() == depz::ErrorCode::END_OF_STREAM) return;
      throw;
    }
    slam.feed(raw);
    if (n % 10 == 0) {
      const Status s = slam.status();
      tell(s, s.frames_skipped, s.frames_taken + s.frames_skipped);
    }
  }
}

}  // namespace

int main(int argc, char **argv) {
  examples::Args args;  // --camera and --recording as in the other examples
  std::string map, save;
  double seconds = 30;
  for (int i = 1; i < argc; i++) {
    const std::string k = argv[i];
    const bool more = i + 1 < argc;
    if (k == "--camera")
      args.camera = more && argv[i + 1][0] != '-' ? argv[++i] : "";
    else if (k == "--recording" && more)
      args.recording = argv[++i];
    else if (k == "--seconds" && more)
      seconds = std::atof(argv[++i]);
    else if (k == "--map" && more)
      map = argv[++i];
    else if (k == "--save" && more)
      save = argv[++i];
    else {
      std::fprintf(stderr,
                   "usage: %s [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]\n",
                   argv[0]);
      return 2;
    }
  }
  long long poses = 0;
  try {
    depz::Context ctx = depz::Context::create();
    depz::Source source = examples::open_source(ctx, args);
    if (args.camera)  // a camera that moves wants short exposures: the ready set EXPOSURE_LOW_BLUR
      source.set_initial_controls_json(
          R"({"auto_exposure": 3, "exposure_min_ms": 0, "exposure_max_ms": 10,)"
          R"( "gain_min": 0, "gain_max": 95, "exposure_priority": 1})");
    Slam slam(source, map);
    source.open();
    if (args.camera)
      walk_live(slam, seconds);
    else
      walk_recording(slam, source);
    slam.stop();
    const Status s = slam.status();
    if (!save.empty()) {
      slam.save_map(save);
      std::printf("map saved: %s\n", save.c_str());
    }
    std::printf("%lld map point(s), left out %lld of %lld pictures\n", static_cast<long long>(s.map_points_count),
                static_cast<long long>(s.frames_skipped), static_cast<long long>(s.frames_taken + s.frames_skipped));
    poses = s.path_count;
  } catch (const depz::DepzError &e) {
    std::fprintf(stderr, "failed: %s (%s)\n", depz::code_name(e.code()), e.what());
  }
  std::printf("%lld pose(s)\n", poses);
  std::fflush(stdout);  // the last line reaches a pipe before the process ends
  return poses > 0 ? 0 : 1;
}
