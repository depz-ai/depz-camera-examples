"""Replay a recording: open the .mkv as a source, say what camera recorded it,
and read every raw frame to the end (no pipeline, no rectification).

    python python/replay_recording.py                    # the sample recording
    python python/replay_recording.py my_session.mkv

Prints "<n> frame(s)" last and fails when it read none.
"""
import argparse
from pathlib import Path

from depz_camera_sdk import MkvSource

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("recording", nargs="?", default=str(SAMPLE))
    args = ap.parse_args()

    source = MkvSource(args.recording, replay_mode="every_frame", pace_playback=False)
    info = source.open()                               # SourceInfo: what the recording holds
    try:
        print(f"recorded by {info.name or '-'} {info.serial or '-'}: "
              f"{info.width}x{info.height}, {info.fps:g} fps")
        n, first_us, last_us = 0, None, None
        while True:
            raw = source.grab(timeout=5.0)
            if raw is None:
                if source.at_eof:                      # the end, not a timeout
                    break
                raise SystemExit("no frame within 5 s")
            first_us = raw.pts_us if first_us is None else first_us
            last_us = raw.pts_us
            n += 1
    finally:
        source.close()
    if n:
        print(f"first frame at {first_us} us, last at {last_us} us")
    print(f"{n} frame(s)")
    return 0 if n > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
