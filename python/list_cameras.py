"""List the attached DEPZ cameras: serial, name, state and, for a usable one,
its family and capture modes. Prints "<n> camera(s)" last; with no camera
attached that is "0 camera(s)" (exit 0).

    python python/list_cameras.py
"""
import depz_camera_sdk as sdk


def main() -> int:
    print(f"DEPZ SDK {sdk.__version__}")
    cameras = sdk.scan_cameras()
    for status in cameras:
        state = status.state.value
        if status.code is not None:
            state += f" ({status.code.value}: {status.message})"
        print(f"{status.serial or '-'}  {status.name or '-'}  {state}")
        cam = status.camera
        if cam is None:          # not usable: nothing more to show
            continue
        print(f"    family {cam.camera_family}")
        for mode in cam.modes:
            print(f"    mode {mode.slug}{' (default)' if mode.is_default else ''}")
    print(f"{len(cameras)} camera(s)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
