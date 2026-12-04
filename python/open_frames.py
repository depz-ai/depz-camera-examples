"""Open a camera (or a recording) and pull rectified frames from a pipeline
without stages: the frame number, the image size and when it was exposed.

    python python/open_frames.py                      # the sample recording
    python python/open_frames.py --camera             # the first usable camera
    python python/open_frames.py --camera RRX6L1PSJ4 --frames 100

Prints "<n> frame(s)" last and fails when it got none.
"""
import argparse
from pathlib import Path

from depz_camera_sdk import (CameraSource, MkvSource, Pipeline, PipelineConfig,
                             Stream, find_camera)

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"


def open_source(args):
    """A live camera with --camera [SERIAL], else the recording, every frame
    of it as fast as it is read."""
    if args.camera is not None:
        return CameraSource(find_camera(args.camera or None))
    return MkvSource(args.recording, replay_mode="every_frame", pace_playback=False)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL",
                    help="a live camera (no serial: the first usable one)")
    ap.add_argument("--recording", default=str(SAMPLE), help="an .mkv recording")
    ap.add_argument("--frames", type=int, default=10, help="at most this many frames")
    args = ap.parse_args()

    pipeline = Pipeline(open_source(args), config=PipelineConfig(streams={Stream.RECTIFIED}))
    n = 0
    with pipeline:                                   # start() ... stop()
        info = pipeline.info().source
        print(f"source {info.name or '-'} {info.serial or '-'}: "
              f"{info.width}x{info.height} @ {info.fps:g} fps, live={info.is_live}")
        while n < args.frames:
            frame = pipeline.get(timeout=10.0)
            if frame is None:                        # end of the recording, or nothing for 10 s
                if (err := pipeline.last_error) is not None:
                    print(f"pipeline: {err.code.value} ({err.message})")
                break
            h, w = frame.rectified_left.shape[:2]
            when = (f"{frame.timing.mid_exposure_ns} ns" if frame.timing is not None
                    else "no timing")
            print(f"frame {frame.frame_number}: rectified {w}x{h}, mid-exposure {when}")
            n += 1
    print(f"{n} frame(s)")
    return 0 if n > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
