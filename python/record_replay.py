"""Record, then replay: a pipeline records what its source delivers (the
camera's own bytes, with the calibration and every frame's timing) into a new
.mkv, and the new file is replayed through a pipeline of its own.

    python python/record_replay.py out/session.mkv              # re-record the sample
    python python/record_replay.py out/session.mkv --camera --frames 60

Fails when the new file replays no frame.
"""
import argparse
from pathlib import Path

from depz_camera_sdk import (CameraSource, MkvSource, Pipeline, PipelineConfig,
                             Stream, find_camera)

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"


def open_source(args):
    if args.camera is not None:
        return CameraSource(find_camera(args.camera or None))
    return MkvSource(args.recording, replay_mode="every_frame", pace_playback=False)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("out", type=Path, help="the new recording (.mkv)")
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL")
    ap.add_argument("--recording", default=str(SAMPLE))
    ap.add_argument("--frames", type=int, default=20, help="frames to record")
    args = ap.parse_args()
    args.out.parent.mkdir(parents=True, exist_ok=True)

    # 1. Record.
    config = PipelineConfig(streams={Stream.RECTIFIED})
    with Pipeline(open_source(args), config=config) as pipeline:
        pipeline.recording.start(str(args.out))
        taken = 0
        while taken < args.frames and pipeline.get(timeout=10.0) is not None:
            taken += 1
        result = pipeline.recording.stop()
    if result.error:
        raise SystemExit(f"the recording failed: {result.error}")
    print(f"recorded {result.frames} frame(s), {result.width}x{result.height} "
          f"{result.capture_mode}, {result.duration_s:.2f} s, {result.dropped} dropped "
          f"-> {result.path}")

    # 2. Replay the new file: every frame once, then the end (get() gives None).
    replay = MkvSource(str(args.out), replay_mode="every_frame", pace_playback=False)
    n = 0
    with Pipeline(replay, config=config) as pipeline:
        while pipeline.get(timeout=10.0) is not None:
            n += 1
        at_eof = pipeline.replay.at_eof
    print(f"replayed {n} frame(s){' to the end' if at_eof else ''}")
    return 0 if n > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
