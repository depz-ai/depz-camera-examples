// Open a camera (or a recording) and pull rectified frames from a pipeline
// without stages: the frame number, the image size and when it was exposed.
//
//   open_frames_cpp [--camera [SERIAL]] [--recording PATH] [--frames N]
//
// Prints "<n> frame(s)" last and fails when it got none.
#include <cstdio>
#include <string>

#include "common.hpp"

int main(int argc, char **argv) {
  examples::Args args = examples::parse(argc, argv);
  if (!args.ok || !args.positional.empty()) {
    std::fprintf(stderr, "usage: %s [--camera [SERIAL]] [--recording PATH] [--frames N]\n", argv[0]);
    return 2;
  }
  int n = 0;
  try {
    depz::Context ctx = depz::Context::create();
    depz::Source source = examples::open_source(ctx, args);
    depz::PipelineConfig pc = depz::pipeline_config();
    pc.streams = DEPZ_STREAM_RECTIFIED;
    depz::Pipeline pipeline = depz::Pipeline::create(source, {}, &pc);
    pipeline.start();
    depz::SourceInfo si = pipeline.source_info();
    std::printf("source %s %s: %dx%d @ %g fps, live=%s\n", si.name[0] ? si.name : "-", si.serial[0] ? si.serial : "-",
                si.width, si.height, si.fps, si.is_live ? "True" : "False");
    while (n < args.frames) {
      depz::Frame frame;
      try {
        frame = pipeline.next(10000);
      } catch (const depz::DepzError &e) {
        if (e.code() == depz::ErrorCode::END_OF_STREAM) break;  // the end of the recording
        throw;
      }
      depz_frame_info_t fi = frame.info();
      depz_image_t img = frame.image(DEPZ_IMAGE_RECTIFIED_LEFT);
      std::string when = "no timing";  // a recording without timing
      try {
        when = std::to_string(frame.timing().mid_exposure_ns) + " ns";
      } catch (const depz::DepzError &) {
      }
      std::printf("frame %lld: rectified %dx%d, mid-exposure %s\n", static_cast<long long>(fi.frame_number), img.width,
                  img.height, when.c_str());
      n++;
    }
    pipeline.stop();
  } catch (const depz::DepzError &e) {
    std::fprintf(stderr, "failed: %s (%s)\n", depz::code_name(e.code()), e.what());
  }
  std::printf("%d frame(s)\n", n);
  std::fflush(stdout);  // the last line reaches a pipe before the process ends
  return n > 0 ? 0 : 1;
}
