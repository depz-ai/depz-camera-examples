# C++ examples

C++17 over `depz/depz.hpp`, the header-only C++ wrapper of the C API: RAII
handles and one exception type, `depz::DepzError` (code, message, details).
No C function is called directly: cameras (`depz::scan_cameras`,
`depz::find_camera(ctx, serial).source()`), recordings (`depz::mkv_source`),
pipelines and the depth stage are all `depz.hpp`'s. `common.hpp` holds the
command line and the choice of source the four programs share.

Built together with the C examples from the repository's root (see
[../c/README.md](../c/README.md)); the programs are `build/cpp/<name>_cpp`
and take the same arguments as the C ones:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/depz-sdk-native-0.3.0-linux-x86_64
cmake --build build
./build/cpp/depth_to_disk_cpp out --frames 5
```

## Neural models: the engine pack

`depth_to_disk` names the Lite Any Stereo model for the device class (0.3.0 has no
default model), and a neural model runs on an engine whose vendor runtime is installed
once per machine with the native archive's CLI, `bin/depz`:

```bash
depz engines install cpu        # ONNX Runtime on the CPU
depz engines install openvino   # Intel CPU / GPU / NPU
depz engines list               # what is installed
```

In 0.3.0 the CLI downloads on Linux only. On Windows and macOS make the pack on a Linux
machine and install it from the file:

```bash
depz engines pack cpu --platform windows-amd64 -o engines.tar   # on Linux (or macos-arm64)
depz engines install --from engines.tar                         # on the target
```

Without an engine `depth_to_disk` stops with "unavailable"; `--model sgbm --variant
360x640` (the classical matcher) needs none.
