"""Point cloud to PLY: the depth stage's point cloud (metres, in the rectified
frame of the eye depth is in) of one frame, coloured from the rectified image,
written as a binary PLY that MeshLab, CloudCompare or Open3D open.

    python python/point_cloud_ply.py out/cloud.ply                 # the sample recording
    python python/point_cloud_ply.py out/cloud.ply --camera --skip 30
    python python/point_cloud_ply.py out/cloud.ply --model sgbm --variant 360x640

The model is named for the device class (device_model), downloaded on first use.

Fails when the frame has no point with depth.
"""
import argparse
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


def write_ply(path: Path, xyz: np.ndarray, bgr: np.ndarray) -> None:
    """Binary little-endian PLY: x y z (float32), red green blue (uint8)."""
    vertex = np.empty(len(xyz), dtype=[("x", "<f4"), ("y", "<f4"), ("z", "<f4"),
                                       ("red", "u1"), ("green", "u1"), ("blue", "u1")])
    vertex["x"], vertex["y"], vertex["z"] = xyz[:, 0], xyz[:, 1], xyz[:, 2]
    vertex["red"], vertex["green"], vertex["blue"] = bgr[:, 2], bgr[:, 1], bgr[:, 0]
    header = ("ply\nformat binary_little_endian 1.0\n"
              f"element vertex {len(xyz)}\n"
              "property float x\nproperty float y\nproperty float z\n"
              "property uchar red\nproperty uchar green\nproperty uchar blue\n"
              "end_header\n")
    with open(path, "wb") as f:
        f.write(header.encode("ascii"))
        f.write(vertex.tobytes())


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("out", type=Path, help="the .ply file")
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL")
    ap.add_argument("--recording", default=str(SAMPLE))
    ap.add_argument("--skip", type=int, default=5,
                    help="frames to skip first (a live camera settles its exposure)")
    ap.add_argument("--model", help="default: the model for this device class (device_model)")
    ap.add_argument("--variant")
    args = ap.parse_args()
    if args.model is None:
        args.model, args.variant = device_model()
    elif args.variant is None:
        ap.error("--model needs --variant")
    args.out.parent.mkdir(parents=True, exist_ok=True)

    model = build_inference(args.model, args.variant)
    pipeline = Pipeline(open_source(args), [DepthStage(model)], PipelineConfig(
        streams={Stream.RECTIFIED, Stream.DEPTH, Stream.CLOUD}, output_drop_policy="block"))
    frame = None
    with pipeline:
        for _ in range(args.skip + 1):
            frame = pipeline.get(timeout=10.0) or frame   # a short recording may end first
    if frame is None or frame.point_cloud is None:
        raise SystemExit("no frame with a point cloud")

    cloud = frame.point_cloud                          # H x W x 3, metres
    colour = frame.rectified_eye                       # the picture the cloud lines up with
    valid = np.isfinite(cloud).all(axis=2) & (frame.depth > 0)
    if colour is None or colour.shape[:2] != cloud.shape[:2]:
        colour = np.full(cloud.shape, 200, np.uint8)  # no image on the cloud's grid: grey
    xyz, bgr = cloud[valid], colour[valid]
    write_ply(args.out, xyz, bgr)
    print(f"frame {frame.frame_number}: {len(xyz)} point(s) of {valid.size} pixel(s) -> {args.out}")
    if len(xyz):
        z = xyz[:, 2]
        print(f"z from {z.min():.3f} m to {z.max():.3f} m, median {np.median(z):.3f} m")
    return 0 if len(xyz) > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
