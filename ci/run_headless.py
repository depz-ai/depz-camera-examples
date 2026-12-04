"""Run one of the window examples (examples/0N_*/...) without a screen, for CI.

    python ci/run_headless.py examples/01_first_depth_map/first_depth_map.py data/sample_stereo.mkv

OpenCV's window calls become no-ops (no key is ever pressed), so the example
runs on the recording until its end, then stops as it would when a camera
goes away. Fails when the example showed no frame.
"""
import runpy
import sys

import cv2

shown = 0


def imshow(name, image):
    global shown
    if image is None or image.size == 0:
        raise SystemExit(f"{name}: an empty image")
    shown += 1


cv2.imshow = imshow
cv2.namedWindow = lambda *a, **k: None
cv2.setMouseCallback = lambda *a, **k: None
cv2.destroyAllWindows = lambda *a, **k: None
cv2.waitKey = lambda *a, **k: -1

script, *args = sys.argv[1:]
sys.argv = [script, *args]
runpy.run_path(script, run_name="__main__")
print(f"[run_headless] {script}: {shown} frame(s) shown")
sys.exit(0 if shown > 0 else 1)
