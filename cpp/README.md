# C++ examples

C++17 over `depz/depz.hpp`, the header-only C++ wrapper of the C API: RAII
handles and one exception type, `depz::DepzError` (code, message, details).
No C function is called directly: cameras (`depz::scan_cameras`,
`depz::find_camera(ctx, serial).source()`), recordings (`depz::mkv_source`),
pipelines and the depth stage are all `depz.hpp`'s. `common.hpp` holds the
command line and the choice of source the six programs share.

Built together with the C examples from the repository's root (see
[../c/README.md](../c/README.md)); the programs are `build/cpp/<name>_cpp`
and take the same arguments as the C ones (`robot_exposure_cpp`: those of `open_frames`):

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/depz-sdk-native-0.10.0-linux-x86_64
cmake --build build
./build/cpp/depth_to_disk_cpp out --frames 5
```

## SLAM

`slam_walk_cpp` takes the arguments of the C one and needs the same extra library
([../c/README.md](../c/README.md#slam)). SLAM's interface is C, `depz/slam.h`; the program shows the
small class a C++ program puts around it.

## A camera on a robot

`robot_exposure_cpp --camera` asks for short exposures (the ready set
`depz::EXPOSURE_LOW_BLUR`) and prints the exposure and gain of every frame. This automatic
exposure runs on Linux with a Varius, a Minima or a Clarity; elsewhere the camera keeps its
own, and the program says which settings were not applied. Always stop the pipeline (or close
the source) at the end: the camera then gets back the settings it had.

## Neural models: the engine pack

`depth_to_disk` names the Lite Any Stereo model for the device class (the SDK has no
default model), and a neural model runs on an engine whose vendor runtime is installed
once per machine with the native archive's CLI, `bin/depz`:

```bash
depz engines install cpu        # ONNX Runtime on the CPU
depz engines install openvino   # Intel CPU / GPU / NPU
depz engines list               # what is installed
```

Offline, or for another machine, make the pack where the CLI can download and install it
from the file:

```bash
depz engines pack cpu --platform windows-amd64 -o engines.tar   # on Linux (or macos-arm64)
depz engines install --from engines.tar                         # on the target
```

Without an engine `depth_to_disk` stops with "unavailable"; `--model sgbm --variant
360x640` (the classical matcher) needs none.
