# C examples

C99 over the SDK's C API (`depz/depz.h`, `depz/inference.h`, `depz/depth.h`).
Download the native SDK for your platform from the SDK's GitHub release
(`depz-sdk-native-<version>-<platform>.tar.gz`, `.zip` on Windows) and unpack
it; then, from the repository's root (it builds the C++ examples too):

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/depz-sdk-native-0.10.0-linux-x86_64
cmake --build build
ctest --test-dir build              # every example on the sample recording
./build/c/open_frames --camera      # the first usable camera
```

| Program | Arguments |
|---|---|
| `list_cameras` | none |
| `open_frames` | `[--camera [SERIAL]] [--recording PATH] [--frames N]` |
| `depth_to_disk` | `OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N] [--model M] [--variant V] [--engine E]` (OUT_DIR is created when missing) |
| `replay_recording` | `[PATH]` |
| `slam_walk` | `[--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]` |

They print what the Python examples of the same name print. Without
`--camera` they replay the sample recording, whose path is compiled in.
Linking: `depz::depz` (base), `depz::depz_depth` (brings `depz_inference`
and `depz`); with pkg-config, `pkg-config --cflags --libs depz-depth`.

## SLAM

`slam_walk` needs one more library, `libdepz_slam`: the archive `depz-slam-native-<version>-<platform>` of the
same release. Unpack it over the SDK's, before `cmake`:

```bash
tar -xzf depz-slam-native-0.10.0-linux-x86_64.tar.gz -C /path/to/depz-sdk-native-0.10.0-linux-x86_64 --strip-components 1
```

Without it the other examples are built and `slam_walk` is not. On Windows it is not built either: the archive
there has no import library, a program loads `depz_slam.dll` at run time. What the program prints, and what
"left out" means: [python/](../python/#slam).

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
