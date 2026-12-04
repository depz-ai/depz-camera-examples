// Replay a recording: open the .mkv as a source, say what camera recorded it,
// and read every raw frame to the end (no pipeline, no rectification).
//
//   replay_recording_cpp [PATH]
//
// Prints "<n> frame(s)" last and fails when it read none.
#include <cstdio>

#include "common.hpp"

int main(int argc, char **argv) {
  examples::Args args = examples::parse(argc, argv);
  if (!args.ok) {
    std::fprintf(stderr, "usage: %s [PATH]\n", argv[0]);
    return 2;
  }
  if (!args.positional.empty()) args.recording = args.positional;
  long long n = 0, first_us = -1, last_us = -1;
  try {
    depz::Context ctx = depz::Context::create();
    depz::Source source = examples::open_source(ctx, args);  // no --camera: the recording
    source.open();
    depz_source_info_t si = source.info();
    std::printf("recorded by %s %s: %dx%d, %g fps\n", si.name[0] ? si.name : "-", si.serial[0] ? si.serial : "-",
                si.width, si.height, si.fps);
    for (;;) {
      depz::Frame frame;
      try {
        frame = source.grab(5000);
      } catch (const depz::DepzError &e) {
        if (e.code() == depz::ErrorCode::END_OF_STREAM) break;  // the end, not a timeout
        throw;
      }
      long long pts = frame.info().pts_us;
      if (first_us < 0) first_us = pts;
      last_us = pts;
      n++;
    }
    source.close();
  } catch (const depz::DepzError &e) {
    std::fprintf(stderr, "failed: %s (%s)\n", depz::code_name(e.code()), e.what());
  }
  if (n > 0) std::printf("first frame at %lld us, last at %lld us\n", first_us, last_us);
  std::printf("%lld frame(s)\n", n);
  std::fflush(stdout);  // the last line reaches a pipe before the process ends
  return n > 0 ? 0 : 1;
}
