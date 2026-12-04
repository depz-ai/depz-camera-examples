// Depth to disk: a pipeline with the depth stage on a camera or a recording;
// each frame's depth (float32, metres, 0 = no depth) is written as a PFM file,
// and the distance at the image centre is printed. Without a calibration that
// gives depth the disparity is written instead (pixels).
//
//   depth_to_disk_cpp OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N]
//                     [--model M] [--variant V] [--engine E]
//
// The model is the one for the device class (examples::device_model: Lite Any
// Stereo V2 S 640x384 on a PC), downloaded on first use; 0.3.0 has no default
// model. "--model sgbm --variant 360x640" runs the classical matcher (no download,
// no engine pack). Prints "<n> file(s) written" last and fails when it wrote
// none. OUT_DIR is created when missing.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>

#include "common.hpp"

namespace {

// PFM: "Pf", width height, -1 (little endian), then the rows bottom up.
bool write_pfm(const std::string &path, const depz_image_t &img) {
  std::ofstream f(path, std::ios::binary);
  f << "Pf\n" << img.width << ' ' << img.height << "\n-1.0\n";
  for (int y = img.height - 1; y >= 0; y--)
    f.write(static_cast<const char *>(img.data) + static_cast<size_t>(y) * img.stride_bytes,
            static_cast<std::streamsize>(img.width * sizeof(float)));
  return static_cast<bool>(f);
}

}  // namespace

int main(int argc, char **argv) {
  examples::Args args = examples::parse(argc, argv);
  if (!args.ok || args.positional.empty()) {
    std::fprintf(stderr,
                 "usage: %s OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N] [--model M] [--variant V] "
                 "[--engine E]\n",
                 argv[0]);
    return 2;
  }
  {
    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::u8path(args.positional), ec);  // UTF-8, as the SDK
    if (ec) {
      std::fprintf(stderr, "cannot create %s: %s\n", args.positional.c_str(), ec.message().c_str());
      return 1;
    }
  }
  int written = 0;
  try {
    depz::Context ctx = depz::Context::create();
    // A neural model's files: downloaded once, then cached (sgbm has none).
    const char *engine = args.engine.empty() ? nullptr : args.engine.c_str();
    if (!depz::is_model_cached(ctx, args.model.c_str(), args.variant.c_str(), engine)) {
      std::fprintf(stderr, "downloading %s %s...\n", args.model.c_str(), args.variant.c_str());
      depz::download_model(ctx, args.model.c_str(), args.variant.c_str(), engine);
    }
    depz::Inference model = depz::Inference::create(ctx, args.model.c_str(), args.variant.c_str(), engine);
    depz::StageHandle depth = depz::make_depth_stage(model);
    depz::Source source = examples::open_source(ctx, args);
    depz::PipelineConfig pc = depz::pipeline_config();
    pc.streams = DEPZ_STREAM_DISPARITY | DEPZ_STREAM_DEPTH;
    pc.output_drop_policy = DEPZ_DROP_BLOCK;  // every frame reaches the disk
    depz::Pipeline pipeline = depz::Pipeline::create(source, {&depth}, &pc);
    pipeline.start();
    while (written < args.frames) {
      depz::Frame frame;
      try {
        frame = pipeline.next(10000);
      } catch (const depz::DepzError &e) {
        if (e.code() == depz::ErrorCode::END_OF_STREAM) break;
        throw;
      }
      std::string what = "depth", unit = " m";
      depz_image_kind kind = DEPZ_IMAGE_DEPTH;
      if (!frame.has_image(kind)) what = "disparity", unit = " px", kind = DEPZ_IMAGE_DISPARITY;
      depz_image_t img = frame.image(kind);
      char name[64];
      std::snprintf(name, sizeof name, "/%s_%06lld.pfm", what.c_str(), static_cast<long long>(frame.info().frame_number));
      std::string path = args.positional + name;
      if (!write_pfm(path, img)) {
        std::fprintf(stderr, "cannot write %s\n", path.c_str());
        break;
      }
      const float *row = reinterpret_cast<const float *>(static_cast<const char *>(img.data) +
                                                         static_cast<size_t>(img.height / 2) * img.stride_bytes);
      std::printf("%s %dx%d, centre %.3f%s\n", path.c_str(), img.width, img.height, row[img.width / 2], unit.c_str());
      written++;
    }
    if (written == 0) {  // why: the pipeline's own last problem
      if (auto err = pipeline.last_error())
        std::fprintf(stderr, "pipeline: %s (%s)\n", depz::code_name(err->code()), err->what());
    }
    pipeline.stop();
  } catch (const depz::DepzError &e) {
    std::fprintf(stderr, "failed: %s (%s)\n", depz::code_name(e.code()), e.what());
  }
  std::printf("%d file(s) written\n", written);
  std::fflush(stdout);  // the last line reaches a pipe before the process ends
  return written > 0 ? 0 : 1;
}
