"""Every model an example can name exists in the SDK's catalog, on every device class.

The examples name their depth model for the device class (device_model(): the SoC names in
/proc/device-tree/compatible). A run on a PC reaches only the PC's branch, so this asks each
example's device_model() for every class and looks each (model, variant) up in list_models()
of the installed SDK. The C, C++ and C# depth_to_disk carry the same table: their lines are
checked against the Python one.

    python ci/check_device_models.py     # exit 0: every (model, variant) exists
"""
import ast
import re
import sys
from pathlib import Path
from unittest import mock

from depz_camera_sdk_inference import list_models

HERE = Path(__file__).resolve().parents[1]

# A /proc/device-tree/compatible of each class (NUL-separated, as the kernel writes it).
CLASSES = {
    "PC (no device tree)": None,
    "RK3588": b"rockchip,rk3588-orangepi-5\0rockchip,rk3588\0",
    "RK3582": b"radxa,rock-5c-lite\0rockchip,rk3582\0rockchip,rk3588s\0",
    "RK3576": b"rockchip,rk3576-evb\0rockchip,rk3576\0",
    "RK3568": b"rockchip,rk3568-evb\0rockchip,rk3568\0",
    "RK3566": b"radxa,zero3\0rockchip,rk3566\0",
    "RK3562": b"rockchip,rk3562-evb\0rockchip,rk3562\0",
    "Raspberry Pi 5": b"raspberrypi,5-model-b\0brcm,bcm2712\0",
    "Jetson AGX Orin": b"nvidia,p3737-0000+p3701-0005\0nvidia,p3701-0005\0nvidia,tegra234\0",
    "VENTUNO Q": b"arduino,monza\0qcom,monaco-monza\0qcom,qcs8300\0",
}


def device_model_of(path: Path):
    """The file's device_model function, compiled alone (the example is not imported: no
    window, no camera)."""
    tree = ast.parse(path.read_text(encoding="utf-8"))
    fn = next((n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == "device_model"), None)
    if fn is None:
        return None
    ns = {"Path": Path, "tuple": tuple}
    exec(compile(ast.Module(body=[fn], type_ignores=[]), str(path), "exec"), ns)
    return ns["device_model"]


def on_class(fn, compatible):
    real = Path.read_bytes

    def read_bytes(self):
        # as_posix: on Windows str() of this path has backslashes.
        if self.as_posix() == "/proc/device-tree/compatible":
            if compatible is None:
                raise FileNotFoundError(self)
            return compatible
        return real(self)

    with mock.patch.object(Path, "read_bytes", read_bytes):
        return fn()


def main() -> int:
    catalog = {(m.slug, v.slug) for m in list_models() for v in m.variants}
    bad = 0
    tables = {}
    files = sorted(HERE.glob("python/*.py")) + sorted(HERE.glob("examples/*/*.py"))
    for path in files:
        fn = device_model_of(path)
        if fn is None:
            continue
        table = {name: on_class(fn, c) for name, c in CLASSES.items()}
        tables[path.relative_to(HERE).as_posix()] = table
        for name, mv in table.items():
            if mv not in catalog:
                print(f"FAIL {path.relative_to(HERE)}: {name} -> {mv} is not in the SDK's catalog")
                bad += 1
    if not tables:
        print("FAIL no example has device_model()")
        return 1
    distinct = {tuple(sorted(t.items())) for t in tables.values()}
    if len(distinct) != 1:
        print("FAIL the examples' device_model() tables differ")
        bad += 1
    reference = next(iter(tables.values()))

    # C, C++, C#: the same (model, variant) pairs as the Python table.
    py_pairs = sorted(set(reference.values()))
    for rel in ("c/depth_to_disk.c", "cpp/common.hpp", "csharp/DepthToDisk/Program.cs"):
        text = (HERE / rel).read_text(encoding="utf-8")
        found = set(re.findall(r'"(lite-any-stereo[a-z-]*)",\s*(?:\*variant = )?"(v2-[sm]-\d+x\d+)"', text))
        if sorted(found) != py_pairs:
            print(f"FAIL {rel}: (model, variant) pairs {sorted(found)} != the Python ones {py_pairs}")
            bad += 1

    for name, mv in reference.items():
        print(f"{name:<22} {mv[0]} {mv[1]}")
    print(f"{len(tables)} example(s) and C/C++/C#: " + ("every model exists" if not bad else f"{bad} problem(s)"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
