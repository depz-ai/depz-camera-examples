// A camera on a robot: short exposures, so that motion does not smear the picture.
// Writes the ready set EXPOSURE_LOW_BLUR and prints the exposure and the gain of
// every frame. The first frames still show the exposure from before the set; where one
// or two frames may have either value, FrameTiming's exposure_uncertainty_ns says how far
// it may be off. A DEPZ Varius, a Varius V, a Minima and a Clarity write both into
// their pictures themselves: then they are the camera's own, but for about 7 frames after a
// change the gain is not known.
//
//   robot_exposure_cpp [--camera [SERIAL]] [--recording PATH] [--frames N]
//
// This automatic exposure is the SDK's own. It runs on Linux with a DEPZ Varius, Minima
// or Clarity. On Windows, on macOS and with an Odin the camera keeps its own automatic
// exposure: the limits of the set are then "not applied", the program goes on, and a
// frame's gain is known only from a camera that writes it. A recording has nothing to set.
//
// Close the source at the end (here: pipeline.stop()): the camera then gets back the
// settings it had. A program that ends without that leaves the camera in manual exposure
// until the SDK opens it again on this computer, so Ctrl-C and SIGTERM only end the loop.
//
// Prints "<n> frame(s)" last and fails when it got none.
#include <csignal>
#include <cstdio>
#include <string>

#include "common.hpp"

static volatile std::sig_atomic_t stopped = 0;

int main(int argc, char **argv) {
  examples::Args args = examples::parse(argc, argv, 60);
  if (!args.ok || !args.positional.empty()) {
    std::fprintf(stderr, "usage: %s [--camera [SERIAL]] [--recording PATH] [--frames N]\n", argv[0]);
    return 2;
  }
  std::signal(SIGINT, [](int) { stopped = 1; });
  std::signal(SIGTERM, [](int) { stopped = 1; });
  int n = 0;
  try {
    depz::Context ctx = depz::Context::create();
    depz::Source source = examples::open_source(ctx, args);
    depz::PipelineConfig pc = depz::pipeline_config();
    pc.streams = DEPZ_STREAM_RAW;
    depz::Pipeline pipeline = depz::Pipeline::create(source, {}, &pc);
    pipeline.start();
    depz::ControlSet camera = pipeline.controls(DEPZ_SCOPE_CAMERA);
    std::string not_applied;
    for (const std::string &name : camera.set_many(depz::EXPOSURE_LOW_BLUR))
      not_applied += (not_applied.empty() ? "" : ", ") + name;
    if (!not_applied.empty())
      std::printf("the SDK's automatic exposure does not run here, not applied: %s\n", not_applied.c_str());
    else  // 10 ms at most; for a fast robot: camera.set("exposure_max_ms", 5)
      std::printf("the longest exposure: %g ms\n", camera.get("exposure_max_ms").value);
    while (n < args.frames && !stopped) {
      depz::Frame frame;
      try {
        frame = pipeline.next(10000);
      } catch (const depz::DepzError &e) {
        if (e.code() == depz::ErrorCode::END_OF_STREAM) break;  // the end of the recording
        throw;
      }
      std::string exposure = "not known", gain = "not known";
      try {
        depz::FrameTiming t = frame.timing();
        char text[32];
        std::snprintf(text, sizeof text, "%.2f ms", static_cast<double>(t.exposure_ns) / 1e6);
        exposure = text;
        if (t.has_gain) {
          std::snprintf(text, sizeof text, "%g", t.gain);
          gain = text;
        }
      } catch (const depz::DepzError &) {  // a recording without timing
      }
      std::printf("frame %lld: exposure %s, gain %s\n", static_cast<long long>(frame.info().frame_number),
                  exposure.c_str(), gain.c_str());
      n++;
    }
    pipeline.stop();  // closes the source; after an error the destructors do
  } catch (const depz::DepzError &e) {
    std::fprintf(stderr, "failed: %s (%s)\n", depz::code_name(e.code()), e.what());
  }
  std::printf("%d frame(s)\n", n);
  std::fflush(stdout);  // the last line reaches a pipe before the process ends
  return n > 0 ? 0 : 1;
}
