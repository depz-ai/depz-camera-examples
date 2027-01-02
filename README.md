# DEPZ Camera Examples — hands-on example projects for DEPZ stereo depth cameras

Seven small, self-contained example projects for the [DEPZ](https://depz.ai/developers/depth-cameras/sdk?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=intro)
stereo depth cameras, and [short SDK examples](#sdk-examples-096-python-c-c-c-rust) in
Python, C, C++, C# and Rust. Each example project is a single Python file, runs in
about ten minutes on a desk, and ends in a number you can check with a tape measure.

Nothing here is a toy demo that only works in the video. Every example project was built
against real hardware and then argued with a ruler, and the measured error —
including where the camera reads short — is written down in each project’s full article on depz.ai.

**Web versions with interactive demos and the full write-ups:** [depz.ai/developers/depth-cameras/example-projects](https://depz.ai/developers/depth-cameras/example-projects?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=article)

These examples are for SDK 0.10.0. The default branch `main` follows the current release; each release has its own
branch (`v0.10.0`, `v0.4.6`, ...) whose `requirements.txt` pins that version:
`git clone --branch v0.10.0 https://github.com/depz-ai/depz-camera-examples.git`.

**This SDK needs new camera firmware: a Varius 28 or newer, a Varius V 29 or newer, a Minima 6 or newer
and a Clarity 5 or newer.** For the Minima this is new since SDK 0.9.10; an Odin needs nothing. A camera
with an older firmware does not open (`legacy_camera`; [list_cameras.py](python/list_cameras.py) shows it) until it
is updated, once: in DEPZ Camera Viewer or DEPZ Camera SLAM with **Update** (also in their Android apps, both 0.9.10 or newer),
or without these programs by
`pip install -U depz-camera-tools` and `python -m depz_camera_tools.update_firmware`, with every program that uses
the camera stopped. It takes about half a minute (do not unplug the camera) and keeps the serial, the
calibration and the correction; picture settings saved in the camera (exposure, white balance) return to their defaults. Recordings
made with an older firmware still play. A camera that cannot be updated now works with an older branch: `v0.9.9`
(a Minima with firmware 5), `v0.9.8`
(a Varius with firmware 12, a Varius V with 13, a Clarity with 4), `v0.9.5`
(a Varius with firmware 8, a Varius V with 7, a Minima with 3, a Clarity with 2), `v0.8.1`
(a Clarity with firmware 1), `v0.8.0` (a Varius with firmware 6), `v0.7.5` (a Varius with 4, a Varius V with 5), `v0.7.4` (a Varius V with 3) or `v0.7.2`.

With the new firmware live video on an iPhone ([ios/](ios/)) no longer stops when the scene goes from near darkness to very much
detail. A Varius, a Varius V and a Minima give 640x360 per eye at 60 pictures a
second, and an iPhone gets live video from them. A Clarity gives an iPhone video too, and has 640x360 per eye at up to 30 pictures a second. The cameras'
4:3 sizes (640x480, 1280x480; on a Clarity 320x240 to 1600x600) are gone. The SDK never offered them: only a program that opens
the camera as a webcam, without the SDK, has to take another size.

At the start of a stream (the first 0.4 to 0.9 seconds at 30 frames per second, longer in little light) the pictures of a
Varius V (firmware 29) can carry a black and white line in their top one to three rows. A Varius has no
such line.

## Languages

| Language | Examples here |
|---|---|
| Python | the seven example projects and eleven short SDK examples |
| C | five short SDK examples ([c/](c/)) |
| C++ | six short SDK examples ([cpp/](cpp/)) |
| C# | five short SDK examples ([csharp/](csharp/)) |
| Rust | one short SDK example, SLAM ([rust/](rust/)) |
| Unity | a minimal project with the SDK's sample scene ([unity/](unity/)) |
| Web page | one page: a camera or a recording, depth, the distance under the mouse ([web/](web/)) |
| iPhone and iPad (Swift) | one small app ([ios/](ios/)) |
| Java, TypeScript / Node.js | none here yet: each language's [SDK docs](https://depz.ai/developers/depth-cameras/docs?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=docs) carry a first program |
| Swift on a Mac, Android (Kotlin) | none yet |

All examples here are for the stereo cameras; there are none yet for the mono Odin
cameras or the wide-angle view window.

## The example projects

Each example project reuses a piece of the one before it, so reading them in order costs
you the least explaining.

| # | Example project | What it does | Checked against a tape |
|---|---|---|---|
| 1 | [First depth map](examples/01_first_depth_map/) | Connect the camera, show a depth map, print the distance under the cursor | camera 2.94 m, tape 2.99 m |
| 2 | [Virtual ruler](examples/02_virtual_ruler/) | Click two points, get the distance between them in metres | A4 sheet, short side: 0.297 m |
| 3 | [Where the floor is](examples/03_floor_detection/) | Point cloud, floor plane, camera height above it; floor green, obstacles red | camera 0.871 m, tape 0.875–0.877 m |
| 4 | [Box measure](examples/04_box_measure/) | Width × depth × height of a parcel, with a 3D wireframe drawn over the frame | 0.274 × 0.269 × 0.247 m vs a taped 0.27 × 0.27 × 0.25 |
| 5 | [Any table is a touchscreen](examples/05_touch_table/) | Table plane plus fingertip: a touch detected to the millimetre | glasses case 33.6 mm, ruler 35 mm |
| 6 | [Virtual fence](examples/06_virtual_fence/) | A guarded zone on the floor, an alarm, and a top-down view | ruler 78.3 cm, tape 80.0 cm |
| 7 | [Depth keying](examples/07_depth_keying/) | Cut the background by distance — a green screen without the green screen | cut at 1.20 m, vanishes at 1.25–1.30 m |

A "3D human skeleton" example project was planned and dropped: these lenses are too narrow
to fit a standing person into a room-sized frame, and bone lengths are not
something a tape measure can settle — so the example project could not keep the promise the
rest of the series makes.

## SDK examples (0.10.0): Python, C, C++, C#, Rust

Short programs, one task each, the same task in every language. Each one runs
without a camera on the sample recording in [`data/`](data/) (one second of a
DEPZ Varius, 24 stereo frames), and on a live camera with `--camera` (or
`--camera SERIAL`).

| Example | What it does | Python | C | C++ | C# | Rust |
|---|---|---|---|---|---|---|
| list cameras | the attached cameras, their state and capture modes | [list_cameras.py](python/list_cameras.py) | [list_cameras.c](c/list_cameras.c) | [list_cameras.cpp](cpp/list_cameras.cpp) | [ListCameras](csharp/ListCameras/Program.cs) | |
| open + frames | a pipeline without stages: rectified frames, their numbers and exposure times | [open_frames.py](python/open_frames.py) | [open_frames.c](c/open_frames.c) | [open_frames.cpp](cpp/open_frames.cpp) | [OpenFrames](csharp/OpenFrames/Program.cs) | |
| depth to disk | the depth stage; every frame's depth as a PFM file | [depth_to_disk.py](python/depth_to_disk.py) | [depth_to_disk.c](c/depth_to_disk.c) | [depth_to_disk.cpp](cpp/depth_to_disk.cpp) | [DepthToDisk](csharp/DepthToDisk/Program.cs) | |
| replay a recording | an .mkv as a source: who recorded it, every raw frame to the end | [replay_recording.py](python/replay_recording.py) | [replay_recording.c](c/replay_recording.c) | [replay_recording.cpp](cpp/replay_recording.cpp) | [ReplayRecording](csharp/ReplayRecording/Program.cs) | |
| camera on a robot | short exposures against motion blur; every frame's exposure and gain. Linux with a Varius, Minima or Clarity; elsewhere the camera keeps its own automatic | [robot_exposure.py](python/robot_exposure.py) | | [robot_exposure.cpp](cpp/robot_exposure.cpp) | | |
| SLAM | the path of a moving camera and a map of the place; says how many pictures were left out | [slam_walk.py](python/slam_walk.py) | [slam_walk.c](c/slam_walk.c) | [slam_walk.cpp](cpp/slam_walk.cpp) | [SlamWalk](csharp/SlamWalk/Program.cs) | [slam_walk.rs](rust/src/bin/slam_walk.rs) |
| record, then replay | record what the source delivers into a new .mkv, replay it | [record_replay.py](python/record_replay.py) | | | | |
| point cloud to PLY | one frame's point cloud, coloured, for MeshLab / CloudCompare / Open3D | [point_cloud_ply.py](python/point_cloud_ply.py) | | | | |
| read the calibration | lens model, eye size, baseline, focal length; the calibration JSON | [calibration_read.py](python/calibration_read.py) | | | | |
| auto-recalibration | how well the eyes line up, and the correction in force | [recalibration_status.py](python/recalibration_status.py) | | | | |
| models and engines | the model catalog and what this computer can run it on | [models_engines.py](python/models_engines.py) | | | | |

How to build and run them: [python/](python/), [c/](c/), [cpp/](cpp/),
[csharp/](csharp/), [rust/](rust/). [web/](web/) is a web page, [ios/](ios/) an app for iPhone and iPad. [unity/](unity/) is a minimal Unity project with the SDK's
Unity package and its sample scene (live depth into a texture).

Every depth stage names its model (the SDK has no default model): the one for
the device class, Lite Any Stereo V2 (`lite-any-stereo`) `v2-s-640x384` on a PC
and on an NVIDIA Jetson (the SDK's default there since 0.7.2),
`lite-any-stereo-m` `v2-m-640x384` on RK3588 / RK3582 / RK3576, `v2-s-320x192` on RK3568 / RK3566 /
RK3562, on a Raspberry Pi and on a VENTUNO Q; it is downloaded on first use.
On a Jetson with the TensorRT engine, `v2-s-1280x736` sees distant scenes finer, at a third of the
speed and from twice the distance: set it in the example's code, or with
`--model lite-any-stereo --variant v2-s-1280x736` where the example has `--model`.
`--model sgbm --variant 360x640` runs the classical matcher (no download, no
engine).

## What the example projects need

- A DEPZ stereo depth camera, connected over USB. It is recognised
  automatically, and its calibration is read from the camera. Without one, any
  example project runs on a recording: `python examples/01_first_depth_map/first_depth_map.py session.mkv`.
- Python 3.10 or newer.
- Windows 10+ (x64), Linux (x86_64 or ARM64, glibc 2.28+) or macOS 15+ on
  Apple Silicon (no Intel Macs). macOS and Jetson: a preview. The SDK itself also runs on Windows 11 ARM64, but these
  example projects do not install there: `requirements.txt` asks for
  `opencv-python` (the examples draw their windows with it), and PyPI has no
  wheel of it for that platform.
- A tape measure. This is not a joke — it is half of every example project.

## Install

Linux / macOS:

```bash
python3 -m venv .venv
.venv/bin/pip install -r requirements.txt
```

Windows (PowerShell):

```powershell
python -m venv .venv
.venv\Scripts\pip install -r requirements.txt
```

`requirements.txt` installs the SDK with OpenVINO (Intel / AMD CPUs, Intel
GPU and NPU) and the ONNX Runtime CPU engine. With an NVIDIA GPU, replace
`cpu` there by `cuda12-bundled` (and add `tensorrt12` for TensorRT); the
[install selector](https://depz.ai/developers/depth-cameras/sdk?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=selector) lists every option.

Then run any example project directly:

```bash
.venv/bin/python examples/01_first_depth_map/first_depth_map.py      # Windows: .venv\Scripts\python examples\01_first_depth_map\first_depth_map.py
```

Example project 5 needs MediaPipe, which has to be installed separately — see
[requirements.txt](requirements.txt) and the
[example project's README](examples/05_touch_table/) for why.

## Continuous integration

[`.github/workflows/examples.yml`](.github/workflows/examples.yml) runs every
example of Python, C, C++ and C# on the sample recording against one SDK version, on
Linux, Windows and macOS (the C and C++ SLAM examples not on Windows), the Rust one on Linux, and builds the web page (macOS: preview;
`gh workflow run examples.yml -f version=0.10.0`).
`ci/run_all.sh python | native PREFIX | csharp VERSION | rust PREFIX` does the same on your
machine.

## Documentation

- SDK documentation and downloads: [depz.ai/developers/depth-cameras/sdk](https://depz.ai/developers/depth-cameras/sdk?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=footer)
- These examples on the website:
  [depz.ai/developers/depth-cameras/example-projects](https://depz.ai/developers/depth-cameras/example-projects?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=example-projects)
- The companion series for the DEPZ USB sensors:
  [depz-sensor-examples](https://github.com/depz-ai/depz-sensor-examples)

## Licence

[MIT](LICENSE) — use the code in your own projects, commercial ones included.
