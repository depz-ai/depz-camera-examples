"""SLAM: where the camera is, the path it took and a map of the place. Prints
the camera's position and how many pictures were left out.

    python python/slam_walk.py                                    # the sample recording (one second)
    python python/slam_walk.py --camera --seconds 60 --save home.map
    python python/slam_walk.py --camera --map home.map            # go on in a saved map

SLAM is a package of its own: pip install 'depz-camera-sdk[slam]'.

On a computer that is too slow for the camera SLAM leaves pictures out, and the
path suffers from it. A live walk therefore prints the share of the last 5
seconds. What helps: a lower frame rate, closing other programs. A recording is
read frame by frame here, so nothing is left out, however slow the computer.

Prints "<n> pose(s)" last and fails when it got none.
"""
import argparse
import time
from collections import deque
from pathlib import Path

from depz_camera_sdk import EXPOSURE_LOW_BLUR, CameraSource, DepzError, MkvSource, find_camera
from depz_camera_sdk_slam import SlamSession, SlamState

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"


def tell(status, left_out: str) -> None:
    m = status.camera_from_world                     # 4 x 4, a point of the world into the camera's axes
    x, y, z = -m[:3, :3].T @ m[:3, 3]                # so the camera is here: x right, y down, z forward
    print(f"{status.state.value}: x {x:.2f} y {y:.2f} z {z:.2f} m, {left_out}")


def walk_live(slam: SlamSession, seconds: float) -> None:
    """The source hands its frames over by itself; ask for the status as often as you like."""
    counts = deque(maxlen=11)                        # (taken, skipped) every half second: 5 seconds
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        time.sleep(0.5)
        s = slam.status()
        if s.state is SlamState.FAILED:
            return
        counts.append((s.frames_taken, s.frames_skipped))
        skipped = counts[-1][1] - counts[0][1]
        total = counts[-1][0] - counts[0][0] + skipped
        tell(s, f"left out {skipped} of the last {total} pictures")


def walk_recording(slam: SlamSession, source: MkvSource) -> None:
    n = 0
    while (raw := source.grab()) is not None:        # None: the end
        slam.feed(raw)
        n += 1
        if n % 10 == 0:
            s = slam.status()
            tell(s, f"left out {s.frames_skipped} of {s.frames_taken + s.frames_skipped} pictures")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL",
                    help="a live camera (no serial: the first usable one)")
    ap.add_argument("--recording", default=str(SAMPLE), help="an .mkv recording")
    ap.add_argument("--seconds", type=float, default=30.0, help="how long to follow a live camera")
    ap.add_argument("--map", help="a saved map to go on in")
    ap.add_argument("--save", help="where to save the map")
    args = ap.parse_args()

    n = 0
    try:
        if args.camera is not None:                  # a camera that moves wants short exposures
            source = CameraSource(find_camera(args.camera or None), initial_controls=EXPOSURE_LOW_BLUR)
        else:
            source = MkvSource(args.recording, replay_mode="every_frame", pace_playback=False)
        with SlamSession(source, map_path=args.map) as slam, source:
            try:
                if args.camera is not None:
                    walk_live(slam, args.seconds)
                else:
                    walk_recording(slam, source)
            except KeyboardInterrupt:
                pass
        if slam.error is not None:                   # what ended the walk by itself
            raise slam.error
        s = slam.status()                            # the path and the map stay readable
        if args.save:
            slam.save_map(args.save)
            print(f"map saved: {args.save}")
        print(f"{s.map_points_count} map point(s), left out {s.frames_skipped} of "
              f"{s.frames_taken + s.frames_skipped} pictures")
        n = s.path_count
    except DepzError as e:
        print(f"failed: {e.code.value} ({e.message})")
        n = 0
    print(f"{n} pose(s)")
    return 0 if n > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
