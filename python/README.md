# Python examples

```bash
python3 -m venv .venv
.venv/bin/pip install -r python/requirements.txt       # the SDK 0.10.0 with the CPU engine and SLAM
.venv/bin/python python/open_frames.py                 # the sample recording
.venv/bin/python python/open_frames.py --camera        # the first usable camera
```

| Script | Run it | What it prints |
|---|---|---|
| `list_cameras.py` | `python python/list_cameras.py` | each camera, its state and modes; `<n> camera(s)` |
| `open_frames.py` | `... [--camera [SERIAL]] [--recording PATH] [--frames N]` | frame number, rectified size, exposure time |
| `robot_exposure.py` | `... [--camera [SERIAL]] [--frames N]` | the exposure and gain of every frame, with short exposures for motion |
| `slam_walk.py` | `... [--camera [SERIAL]] [--seconds N] [--map PATH] [--save PATH]` | the camera's position, how many pictures were left out |
| `depth_to_disk.py` | `... OUT_DIR [--model M --variant V --engine E]` | a PFM file per frame, the centre distance |
| `replay_recording.py` | `... [PATH]` | who recorded it, the frame count |
| `record_replay.py` | `... OUT.mkv [--camera]` | the recording's result, the frames replayed |
| `point_cloud_ply.py` | `... OUT.ply [--skip N]` | the points written, their depth range |
| `calibration_read.py` | `... [--camera] [--json OUT.json]` | lens model, eye size, baseline, focal length |
| `recalibration_status.py` | `... [--camera] [--frames N]` | the status every few frames, the correction |
| `models_engines.py` | `python python/models_engines.py` | the model catalog, the engines here |

Every script that takes frames accepts `--camera` (the first usable camera) or
`--camera SERIAL`; without it, it replays `--recording` (default:
`data/sample_stereo.mkv`). Each one exits with 1 when it got no frame.

`robot_exposure.py` sets the SDK's automatic exposure for a moving camera. That automatic
runs on Linux with a Varius, a Minima or a Clarity; elsewhere the camera keeps its own, and
the script says which settings were not applied.

## SLAM

`slam_walk.py` follows a moving camera: its position (metres from where it started: x right,
y down, z forward), the path and a map of the place, which `--save` writes and `--map` goes on in.
SLAM is a package of its own, `pip install 'depz-camera-sdk[slam]'`; an x86 processor needs AVX2,
FMA and BMI2 (Intel since 2013, AMD since 2015).

Look at "left out": on a computer that is too slow for the camera SLAM leaves pictures out, and the
path suffers from it. The program prints the share of the last 5 seconds. What helps: a lower frame
rate, closing other programs. The sample recording is read frame by frame, so nothing is left out there;
it is one second long and shows that everything runs, not how well SLAM follows a walk.

The position is a guess in the dark, at plain walls and after a jolt (`lost`); `no_depth`: the two eyes
find no common points. The map file and the interface may change in the next versions.

## Recalibration and models

`recalibration_status.py` keeps the correction in memory (`persist=False`):
it never writes to the camera. A program of your own that leaves the
`RecalibrationConfig` out gets the SDK's default for a live camera:
continuous recalibration, the correction stored in the camera.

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
