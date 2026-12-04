"""Depth to disk: a pipeline with the depth stage on a camera or a recording;
each frame's depth (float32, metres, 0 = no depth) is written as a PFM file,
and the distance at the image centre is printed.

    python python/depth_to_disk.py out/                       # the sample recording
    python python/depth_to_disk.py out/ --camera --frames 30  # the first usable camera
    python python/depth_to_disk.py out/ --model sgbm --variant 360x640

The model is named for the device class (device_model: Lite Any Stereo V2 S
640x384 on a PC), downloaded on first use; "sgbm" (the classical matcher)
needs no download and no engine. Prints "<n> file(s)
written" last and fails when it wrote none. The same program in C, C++ and C#
writes the same files.
"""
import argparse
import sys
from pathlib import Path

import numpy as np

from depz_camera_sdk import (CameraSource, MkvSource, Pipeline, PipelineConfig,
                             Stream, find_camera)
from depz_camera_sdk_depth import DepthStage
from depz_camera_sdk_inference import build_inference

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"

def device_model() -> tuple[str, str]:
    """The depth model for this device class (0.3.0 has no default model: every
    depth stage names one). Lite Any Stereo V2: M 640x384 (lite-any-stereo-m) on
    the strong Rockchip NPUs (RK3588 / RK3582 / RK3576), S 480x288 on the weak ones (RK3568 / RK3566 /
    RK3562), S 320x192 on a Raspberry Pi, S 640x384 on a PC."""
    try:
        soc = Path("/proc/device-tree/compatible").read_bytes().decode("ascii", "replace").lower()
    except OSError:
        soc = ""
    if any(s in soc for s in ("rk3588", "rk3582", "rk3576")):
        return "lite-any-stereo-m", "v2-m-640x384"
    if any(s in soc for s in ("rk3568", "rk3566", "rk3562")):
        return "lite-any-stereo", "v2-s-480x288"
    if "raspberrypi" in soc:
        return "lite-any-stereo", "v2-s-320x192"
    return "lite-any-stereo", "v2-s-640x384"


def open_source(args):
    if args.camera is not None:
        return CameraSource(find_camera(args.camera or None))
    return MkvSource(args.recording, replay_mode="every_frame", pace_playback=False)


def write_pfm(path: Path, image: np.ndarray) -> None:
    """PFM: "Pf", width height, -1 (little endian), the rows bottom up."""
    h, w = image.shape
    with open(path, "wb") as f:
        f.write(f"Pf\n{w} {h}\n-1.0\n".encode("ascii"))
        f.write(np.ascontiguousarray(image[::-1], dtype="<f4").tobytes())


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("out_dir", type=Path)
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL")
    ap.add_argument("--recording", default=str(SAMPLE))
    ap.add_argument("--frames", type=int, default=10)
    ap.add_argument("--model", help="default: the model for this device class (device_model)")
    ap.add_argument("--variant")
    ap.add_argument("--engine", default=None, help="an engine slug; default: the SDK's choice")
    args = ap.parse_args()
    if args.model is None:
        args.model, args.variant = device_model()
    elif args.variant is None:
        ap.error("--model needs --variant")
    args.out_dir.mkdir(parents=True, exist_ok=True)

    model = build_inference(args.model, args.variant, engine=args.engine)
    pipeline = Pipeline(open_source(args), [DepthStage(model)], PipelineConfig(
        streams={Stream.DISPARITY, Stream.DEPTH},
        output_drop_policy="block"))                 # every frame reaches the disk
    written = 0
    with pipeline:
        while written < args.frames:
            frame = pipeline.get(timeout=10.0)
            if frame is None:
                if (err := pipeline.last_error) is not None:
                    print(f"pipeline: {err.code.value} ({err.message})", file=sys.stderr)
                break
            what, image = "depth", frame.depth
            if image is None:                        # no calibration that gives depth
                what, image = "disparity", frame.disparity
            path = args.out_dir / f"{what}_{frame.frame_number:06d}.pfm"
            write_pfm(path, image)
            h, w = image.shape
            centre = float(image[h // 2, w // 2])
            print(f"{path} {w}x{h}, centre {centre:.3f}{' m' if what == 'depth' else ' px'}")
            written += 1
    print(f"{written} file(s) written")
    return 0 if written > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
