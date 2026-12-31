#!/usr/bin/env bash
# Runs every example of one language on the sample recording (no camera), as CI does.
#
#   ci/run_all.sh python              # `python` has the SDK installed (pip install -r python/requirements.txt)
#   ci/run_all.sh native PREFIX       # PREFIX: an unpacked depz-sdk-native-<version>-<platform> archive
#   ci/run_all.sh csharp VERSION      # the Depz.Camera.Sdk version (NuGet form: 0.3.0, 0.3.0-rc.1);
#                                     # a package not on nuget.org goes into csharp/packages/ first
#   ci/run_all.sh rust PREFIX         # PREFIX: as for native, with the SLAM archive unpacked over it
#
# The C and C++ SLAM examples need the SLAM archive unpacked over PREFIX (c/README.md); without it, and on
# Windows, they are skipped. DEPZ_EXAMPLES_SLAM=1 makes a missing SLAM library a failure (CI).
#
# The depth examples name a neural model, so the native and C# runs first install the CPU
# engine pack (ONNX Runtime) with the native archive's CLI: PREFIX/bin/depz for native, the
# DEPZ_CLI environment variable for C# (the same CLI, from the native archive). With
# DEPZ_ENGINES_FROM=engines.tar it installs that pack instead of downloading (Windows and
# macOS in 0.3.0: the CLI downloads on Linux only; make the pack there with
# `depz engines pack cpu --platform windows-amd64 -o engines.tar`).
#
# Every example must exit 0: each one fails by itself when it got no frame or
# wrote no file. Exits with the number of examples that failed (0: all ran).
# Window examples (examples/0N_*) run headless (ci/run_headless.py) unless
# DEPZ_EXAMPLES_LEGACY=0; example 5 needs MediaPipe and runs only with
# DEPZ_EXAMPLES_MEDIAPIPE=1.
set -uo pipefail
here="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
sample="$here/data/sample_stereo.mkv"
out="$(mktemp -d "${TMPDIR:-/tmp}/run_all.XXXXXX")"
failed=0
names=()

run() {  # run NAME COMMAND...: one example, its output, its verdict
  local name="$1"; shift
  echo "::group::$name"
  "$@"
  local rc=$?
  echo "::endgroup::"
  if [ "$rc" = 0 ]; then echo "PASS $name"; else echo "FAIL $name (exit $rc)"; failed=$((failed + 1)); names+=("$name"); fi
}

engines() {  # engines CLI: the CPU engine pack, before the depth examples
  local cli="$1"
  if [ -n "${DEPZ_ENGINES_FROM:-}" ]; then
    "$cli" engines install --from "$DEPZ_ENGINES_FROM" || exit 100
  else
    "$cli" engines install cpu || exit 100
  fi
}

case "${1:-}" in
  python)
    py=python
    run python/list_cameras        $py "$here/python/list_cameras.py"
    run ci/check_device_models     $py "$here/ci/check_device_models.py"
    run python/models_engines      $py "$here/python/models_engines.py"
    run python/open_frames         $py "$here/python/open_frames.py" --frames 10
    run python/robot_exposure      $py "$here/python/robot_exposure.py"
    run python/replay_recording    $py "$here/python/replay_recording.py"
    run python/calibration_read    $py "$here/python/calibration_read.py" --json "$out/calibration.json"
    run python/depth_to_disk       $py "$here/python/depth_to_disk.py" "$out/depth" --frames 3
    run python/record_replay       $py "$here/python/record_replay.py" "$out/session.mkv"
    run python/point_cloud_ply     $py "$here/python/point_cloud_ply.py" "$out/cloud.ply"
    run python/recalibration_status $py "$here/python/recalibration_status.py"
    run python/slam_walk           $py "$here/python/slam_walk.py" --save "$out/walk.map"
    if [ "${DEPZ_EXAMPLES_LEGACY:-1}" != 0 ]; then
      for s in "$here"/examples/0*/*.py; do
        case "$s" in
          */05_touch_table/*) [ "${DEPZ_EXAMPLES_MEDIAPIPE:-0}" = 1 ] || { echo "SKIP $(basename "$s") (needs MediaPipe)"; continue; } ;;
        esac
        run "examples/$(basename "$(dirname "$s")")" $py "$here/ci/run_headless.py" "$s" "$sample"
      done
    fi
    ;;
  native)
    prefix="${2:?usage: ci/run_all.sh native PREFIX}"
    cli="$prefix/bin/depz"; [ -x "$cli" ] || cli="$prefix/bin/depz.exe"
    engines "$cli"
    cmake -S "$here" -B "$out/build" -DCMAKE_PREFIX_PATH="$prefix" -DCMAKE_BUILD_TYPE=Release || exit 100
    cmake --build "$out/build" --config Release || exit 100
    for t in list_cameras open_frames replay_recording depth_to_disk; do
      for lang in c cpp; do
        run "$lang/$t" ctest --test-dir "$out/build" -C Release --output-on-failure -R "^$lang\\.$t\$"
      done
    done
    run cpp/robot_exposure ctest --test-dir "$out/build" -C Release --output-on-failure -R '^cpp\.robot_exposure$'
    if [ -e "$prefix/lib/libdepz_slam.so.0" ] || [ -e "$prefix/lib/libdepz_slam.0.dylib" ] || [ "${DEPZ_EXAMPLES_SLAM:-0}" = 1 ]; then
      for lang in c cpp; do  # no such test (no library): ctest fails
        run "$lang/slam_walk" ctest --test-dir "$out/build" -C Release --output-on-failure --no-tests=error -R "^$lang\.slam_walk\$"
      done
    else echo "SKIP c/slam_walk, cpp/slam_walk (no SLAM library in $prefix/lib)"; fi
    ;;
  csharp)
    version="${2:?usage: ci/run_all.sh csharp VERSION}"
    if [ -n "${DEPZ_CLI:-}" ]; then engines "$DEPZ_CLI"; else echo "DEPZ_CLI not set: the CPU engine pack must already be installed"; fi
    cd "$here/csharp" || exit 100
    for p in ListCameras OpenFrames ReplayRecording DepthToDisk SlamWalk; do
      dotnet build "$p" -c Release -p:DepzSdkVersion="$version" -o "$out/bin/$p" || { echo "FAIL csharp/$p (build)"; failed=$((failed + 1)); names+=("csharp/$p"); continue; }
    done
    run csharp/ListCameras     "$out/bin/ListCameras/ListCameras"
    run csharp/OpenFrames      "$out/bin/OpenFrames/OpenFrames" --frames 10
    run csharp/ReplayRecording "$out/bin/ReplayRecording/ReplayRecording"
    run csharp/DepthToDisk     "$out/bin/DepthToDisk/DepthToDisk" "$out/depth" --frames 3
    run csharp/SlamWalk        "$out/bin/SlamWalk/SlamWalk" --save "$out/walk.map"
    ;;
  rust)
    prefix="$(cd "${2:?usage: ci/run_all.sh rust PREFIX}" && pwd)" || exit 100
    export DEPZ_LIB_DIR="$prefix/lib" CARGO_TARGET_DIR="$out/rust"
    export LD_LIBRARY_PATH="$DEPZ_LIB_DIR" DYLD_LIBRARY_PATH="$DEPZ_LIB_DIR"
    cargo build --manifest-path "$here/rust/Cargo.toml" || exit 100
    run rust/slam_walk "$out/rust/debug/slam_walk" --save "$out/walk.map"
    ;;
  *) echo "usage: ci/run_all.sh python | native PREFIX | csharp VERSION | rust PREFIX" >&2; exit 2 ;;
esac

if [ "$failed" = 0 ]; then echo "all examples ran"; else echo "$failed example(s) failed: ${names[*]}"; fi
exit "$failed"
