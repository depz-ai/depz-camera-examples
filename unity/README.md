# Unity

A minimal Unity project with the DEPZ camera SDK's Unity package,
`com.depz.camera-sdk`, and its sample scene (live depth into a `Texture2D`).

## Install the package

The package is a tarball of the SDK's GitHub release:
`com.depz.camera-sdk-0.4.5.tgz`. Put it into `unity/Packages/` (this project's
`Packages/manifest.json` references it there, `file:com.depz.camera-sdk-0.4.5.tgz`)
and open the project (Unity 2021.3 or newer; the project is saved with 6000.3.5f2).
In a project of your own: **Window > Package Manager > + > Add package from tarball**.

Then, on the package's page, **Samples > Live depth > Import**, and open
`Assets/Samples/DEPZ Camera SDK/0.4.5/Live depth/LiveDepth.unity`. Its `DepzLiveDepth`
component shows the first camera's depth in a `Texture2D`; set `RecordingPath` to an
`.mkv` (for instance `data/sample_stereo.mkv` of this repository) to play a recording
instead, and `MaxFrames` to stop after that many frames. A player takes the same as
`-depzRecording <path>` and `-depzFrames <n>` on its command line.

The package carries the native libraries of every platform (Windows x64, Linux x64 and
ARM64, macOS 15+ on Apple Silicon) as plugins; nothing else is installed for the classical
matcher (`sgbm`). macOS: preview, not fully verified in 0.4.5. Jetson: preview, not fully verified in 0.4.5.

## Neural models: the engines

A neural model (`lite-any-stereo`, ...) runs on an engine whose vendor runtime is installed
once per machine, with the `depz` command line of the native SDK:

    depz engines list
    depz engines install cpu              # ONNX Runtime, CPU
    depz engines install openvino         # Intel CPU / GPU / NPU
    depz engines install cuda12           # NVIDIA

An engine without its runtime is listed as unavailable, with the command that installs it.
A built player needs the same runtimes on the machine it runs on.

## IL2CPP and AOT

- IL2CPP works: the SDK's callbacks are static `[MonoPInvokeCallback]` methods and nothing
  generic is marshalled.
- With managed stripping set to High, keep the assembly (`Assets/link.xml`:
  `<linker><assembly fullname="Depz.Camera.Sdk" preserve="all"/></linker>`).
- Callbacks of a running pipeline (your own `Stage` or `CustomFrameSource`) come from the
  SDK's threads: never touch Unity objects there. Hand the data to the main thread (a
  `ConcurrentQueue` read in `Update`), as the sample does.

## Check

    Unity -batchmode -nographics -projectPath unity -executeMethod DepzExamplesCheck.Run -logFile -

opens the sample's scene and replays `data/sample_stereo.mkv` through the SDK; exit 0
when it read every frame. Import the sample first (above), in an earlier Unity session: a
sample imported in the same call has its scripts compiled only after a domain reload. CI runs it (`.github/workflows/examples.yml`, job `unity`) when the repository has the Unity
licence secrets (`UNITY_LICENSE`, `UNITY_EMAIL`, `UNITY_PASSWORD`); without them the job is
skipped with a note in the run summary, and a release run (`-f release=true`) fails.
