"""Read a calibration: a camera's (the SDK takes it from the camera, from this
computer's copy or from depz.ai, and says which; nothing is written into the
camera here) or the one a recording was made with. Prints its
lens model, eye size, baseline and focal length, and saves the SDK's
calibration JSON, which Calibration.from_json reads back.

    python python/calibration_read.py                         # the sample recording
    python python/calibration_read.py --camera --json out/calibration.json
"""
import argparse
from pathlib import Path

from depz_camera_sdk import Calibration, MkvSource, find_camera

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"


def read_calibration(args) -> Calibration:
    if args.camera is not None:
        camera = find_camera(args.camera or None)
        print(f"camera {camera.name} {camera.serial}, calibration from "
              f"{camera.calibration_source.value}")
        return camera.base_calibration
    source = MkvSource(args.recording)
    source.open()
    try:
        print(f"recording {args.recording}")
        return source.base_calibration
    finally:
        source.close()


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL")
    ap.add_argument("--recording", default=str(SAMPLE))
    ap.add_argument("--json", type=Path, help="save the calibration JSON here")
    args = ap.parse_args()

    cal = read_calibration(args)
    w, h = cal.image_size
    print(f"lens model {cal.lens_model.value}, {'stereo' if cal.is_stereo else 'mono'}, "
          f"eyes {w}x{h}")
    if cal.is_stereo:
        print(f"baseline {cal.baseline_m * 1000:.2f} mm")
    print(f"focal length {cal.focal_native_px:.2f} px")

    text = cal.to_json()
    again = Calibration.from_json(text)               # the JSON is the whole calibration
    assert again.lens_model == cal.lens_model and again.image_size == cal.image_size
    if args.json:
        args.json.parent.mkdir(parents=True, exist_ok=True)
        args.json.write_text(text, encoding="utf-8")
        print(f"saved {len(text)} bytes -> {args.json}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
