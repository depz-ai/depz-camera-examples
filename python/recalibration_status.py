"""Auto-recalibration status: the pipeline measures how well the two eyes still
line up and corrects the calibration as the camera ages. This example only
watches: it turns recalibration on (a recording has it off by default) and
keeps the correction in memory (persist off: nothing is written to the
camera), printing the status as frames go by and the changes at the end.

    python python/recalibration_status.py                    # the sample recording
    python python/recalibration_status.py --camera --frames 300

A live camera recalibrates by default and stores the correction in the
camera; drop the RecalibrationConfig below to get that behaviour.
"""
import argparse
from pathlib import Path

from depz_camera_sdk import (CameraSource, MkvSource, Pipeline, PipelineConfig,
                             RecalibrationConfig, RecalibrationMode, Stream, find_camera)

SAMPLE = Path(__file__).resolve().parents[1] / "data" / "sample_stereo.mkv"


def open_source(args):
    if args.camera is not None:
        return CameraSource(find_camera(args.camera or None))
    return MkvSource(args.recording, replay_mode="every_frame", pace_playback=False)


def show(st) -> str:
    if not st.available:
        return f"unavailable ({st.code.value if st.code else '-'})"
    row = "-" if st.row_misalignment_px is None else f"{st.row_misalignment_px:.3f} px"
    shift = "-" if st.distance_shift_px is None else f"{st.distance_shift_px:+.3f} px"
    return (f"{st.state.value:<11} shape {st.shape_grade.value:<7} rows {row:<10} "
            f"distance {st.distance.value:<10} shift {shift:<10} "
            f"points {st.points:<5} measurements {st.measurements} "
            f"corrections {st.corrections_applied}")


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--camera", nargs="?", const="", metavar="SERIAL")
    ap.add_argument("--recording", default=str(SAMPLE))
    ap.add_argument("--frames", type=int, default=24)
    ap.add_argument("--every", type=int, default=4, help="print the status every N frames")
    args = ap.parse_args()

    config = PipelineConfig(
        streams={Stream.RECTIFIED},
        recalibration=RecalibrationConfig(mode=RecalibrationMode.CONTINUOUS,
                                          persist=False, web_copy=False))
    n = 0
    with Pipeline(open_source(args), config=config) as pipeline:
        recal = pipeline.recalibration
        print("start:", show(recal.status()))
        while n < args.frames:
            frame = pipeline.get(timeout=10.0)
            if frame is None:
                break
            n += 1
            if n % args.every == 0:
                print(f"frame {frame.frame_number:4d}:", show(recal.status()))
        st = recal.status()
        print("end:  ", show(st))
        c = st.correction
        print(f"correction in force (rad): pitch {c.pitch:+.5f} roll {c.roll:+.5f} "
              f"yaw {c.yaw:+.5f} ty {c.ty:+.5f}; storage: {st.storage}")
        for event in recal.history():
            print(f"event {event.kind}: {event.before_px} -> {event.after_px} px")
    print(f"{n} frame(s)")
    return 0 if n > 0 else 1


if __name__ == "__main__":
    raise SystemExit(main())
