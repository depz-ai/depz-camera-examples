# C# examples

.NET 8 over the `Depz.Camera.Sdk` NuGet package (it carries the native
libraries of every platform). The version is a build property:

```bash
cd csharp
dotnet run --project OpenFrames -p:DepzSdkVersion=0.3.0
dotnet run --project OpenFrames -p:DepzSdkVersion=0.3.0 -- --camera
dotnet run --project DepthToDisk -p:DepzSdkVersion=0.3.0 -- out --frames 5
```

A package that is not on nuget.org (a release candidate from the SDK's GitHub
release, `Depz.Camera.Sdk.0.3.0-rc.1.nupkg`) goes into `csharp/packages/`;
`nuget.config` reads that folder too.

| Project | Arguments |
|---|---|
| `ListCameras` | none |
| `OpenFrames` | `[--camera [SERIAL]] [--recording PATH] [--frames N]` |
| `DepthToDisk` | `OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N] [--model M] [--variant V] [--engine E]` |
| `ReplayRecording` | `[PATH]` |

They print what the Python, C and C++ examples of the same name print. The
sample recording is copied beside each program and is the default source.

## Neural models: the engine pack

`DepthToDisk` names the Lite Any Stereo model for the device class (0.3.0 has no
default model), and a neural model runs on an engine whose vendor runtime is installed
once per machine with the native archive's CLI, `bin/depz` (the NuGet package carries the
libraries, not the CLI: take `bin/depz` from `depz-sdk-native-<version>-<platform>` of the
SDK's release):

```bash
depz engines install cpu        # ONNX Runtime on the CPU
depz engines install openvino   # Intel CPU / GPU / NPU
depz engines list               # what is installed
```

In 0.3.0 the CLI downloads on Linux only. On Windows and macOS make the pack on a Linux
machine and install it from the file:

```bash
depz engines pack cpu --platform windows-amd64 -o engines.tar   # on Linux (or macos-arm64)
depz engines install --from engines.tar                         # on the target
```

Without an engine `DepthToDisk` stops with "unavailable"; `--model sgbm --variant
360x640` (the classical matcher) needs none.
