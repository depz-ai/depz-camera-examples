// List the attached DEPZ cameras: serial, name, state and, for a usable one,
// its family and capture modes. Prints "<n> camera(s)" last; with no camera
// attached that is "0 camera(s)" (exit 0).
//
//   list_cameras_cpp
#include <depz/depz.hpp>

#include <cstdio>

int main() {
  try {
    std::printf("DEPZ SDK %s\n", depz::version());
    depz::Context ctx = depz::Context::create();
    std::vector<depz::CameraStatus> cameras = depz::scan_cameras(ctx);
    for (const depz::CameraStatus &st : cameras) {
      const char *state = st.state == DEPZ_CAMERA_USABLE         ? "usable"
                          : st.state == DEPZ_CAMERA_NEEDS_UPDATE ? "needs_update"
                                                                 : "unusable";
      std::printf("%s  %s  %s", st.serial.empty() ? "-" : st.serial.c_str(), st.name.empty() ? "-" : st.name.c_str(),
                  state);
      if (st.code != depz::ErrorCode::OK) std::printf(" (%s)", depz::code_name(st.code));
      std::printf("\n");
      if (!st.camera) continue;  // not usable: nothing more to show
      std::printf("    family %s\n", st.camera->camera_family().c_str());
      for (const depz::CaptureMode &m : st.camera->modes())
        std::printf("    mode %s%s\n", m.slug, m.is_default ? " (default)" : "");
    }
    std::printf("%u camera(s)\n", static_cast<unsigned>(cameras.size()));
    std::fflush(stdout);  // the last line reaches a pipe before the process ends
    return 0;
  } catch (const depz::DepzError &e) {
    std::fprintf(stderr, "failed: %s (%s)\n", depz::code_name(e.code()), e.what());
    return 1;
  }
}
