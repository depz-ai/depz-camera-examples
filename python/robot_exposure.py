"""A camera on a robot: short exposures, so that motion does not smear the
picture. Writes the ready set EXPOSURE_LOW_BLUR and prints the exposure and
the gain of every frame. The first frames still show the exposure from before
the set; where one or two frames may have either value,
`timing.exposure_uncertainty_ns` says how far it may be off. A DEPZ Varius,
a Varius V, a Minima and a Clarity write both into their pictures themselves: then they
are the camera's own, but for about 7 frames after a change the gain is not known.

    python python/robot_exposure.py --camera          # the first usable camera
    python python/robot_exposure.py                   # the sample recording (nothing to set there)

This automatic exposure is the SDK's own. It runs on Linux with a DEPZ Varius,
Minima or Clarity. On Windows, on macOS and with an Odin the camera keeps its
own automatic exposure: the limits of the set are then "not applied", the
program goes on, and a frame's gain is known only from a camera that writes it.

Close the source at the end (here: the end of `with`): the camera then gets
back the settings it had. A program that is killed leaves the camera in manual
exposure until the SDK opens it again on this computer.

Prints "<n> frame(s)" last and fails when it got none.
"""
import argparse
import signal
import sys
from pathlib import Path

from depz_camera_sdk import (EXPOSURE_LOW_BLUR, CameraSource, MkvSource, Pipeline,
                             PipelineConfig, Stream, find_camera)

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
    ap.add_argument("--frames", type=int, default=60, help="at most this many frames")
    args = ap.parse_args()

    # A robot's service manager stops a program with SIGTERM: leave through `with` then too.
    signal.signal(signal.SIGTERM, lambda *_: sys.exit(1))

    pipeline = Pipeline(open_source(args), config=PipelineConfig(streams={Stream.RAW}))
    n = 0
    with pipeline:                                   # start() ... stop(), which closes the source
        camera = pipeline.controls("camera")
        not_applied = camera.set_many(EXPOSURE_LOW_BLUR)
        if not_applied:
            print(f"the SDK's automatic exposure does not run here, not applied: {', '.join(not_applied)}")
        else:                                        # 10 ms at most; for a fast robot: 5
            print(f"the longest exposure: {camera.get('exposure_max_ms'):g} ms")
        while n < args.frames:
            frame = pipeline.get(timeout=10.0)
            if frame is None:                        # end of the recording, or nothing for 10 s
                if (err := pipeline.last_error) is not None:
                    print(f"pipeline: {err.code.value} ({err.message})")
                break
            t = frame.timing
            exposure = f"{t.exposure_ns / 1e6:.2f} ms" if t is not None else "not known"
            gain = f"{t.gain:g}" if t is not None and t.gain is not None else "not known"
            print(f"frame {frame.frame_number}: exposure {exposure}, gain {gain}")
            n += 1
    print(f"{n} frame(s)")
    return 0 if n > 0 else 1


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except KeyboardInterrupt:                        # Ctrl-C: `with` has closed the camera already
        raise SystemExit(130) from None
