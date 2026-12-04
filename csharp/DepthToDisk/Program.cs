// Depth to disk: a pipeline with the depth stage on a camera or a recording; each frame's
// depth (float32, metres, 0 = no depth) is written as a PFM file, and the distance at the
// image centre is printed. Without a calibration that gives depth the disparity is written.
//   dotnet run --project DepthToDisk -- OUT_DIR [--camera [SERIAL]] [--recording PATH]
//       [--frames N] [--model M] [--variant V] [--engine E]
// The model is the one for the device class (DeviceModel: Lite Any Stereo V2 S 640x384 on a
// PC), downloaded on first use; 0.3.0 has no default model. "--model sgbm --variant 360x640"
// runs the classical matcher (no download, no engine pack). Prints "<n> file(s) written" last
// and fails when it wrote none.
using System.Text;
using Depz.Camera.Sdk;

System.Globalization.CultureInfo.CurrentCulture = System.Globalization.CultureInfo.InvariantCulture;  // "1.5", never "1,5"

string? outDir = null, camera = null, engine = null;
var recording = Path.Combine(AppContext.BaseDirectory, "sample_stereo.mkv");
string? model = null, variant = null;
var frames = 10;
for (var i = 0; i < args.Length; i++)
{
    switch (args[i])
    {
        case "--camera": camera = i + 1 < args.Length && !args[i + 1].StartsWith("-") ? args[++i] : ""; break;
        case "--recording": recording = args[++i]; break;
        case "--frames": frames = int.Parse(args[++i]); break;
        case "--model": model = args[++i]; break;
        case "--variant": variant = args[++i]; break;
        case "--engine": engine = args[++i]; break;
        default:
            if (outDir == null && !args[i].StartsWith("-")) { outDir = args[i]; break; }
            outDir = null; i = args.Length; break;
    }
}
if (model == null) (model, variant) = DeviceModel();  // no --model: the device class's
if (outDir == null || variant == null)
{
    Console.Error.WriteLine("usage: DepthToDisk OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N] [--model M] [--variant V] [--engine E]");
    return 2;
}
Directory.CreateDirectory(outDir);

var written = 0;
try
{
    // A neural model's files: downloaded once, then cached (sgbm has none).
    if (!DepzInference.IsModelCached(model, variant, engine))
    {
        Console.Error.WriteLine($"downloading {model} {variant}...");
        DepzInference.DownloadModel(model, variant, engine);
    }
    using var inference = DepzInference.BuildInference(model, variant, engine);
    FrameSource source = camera != null
        ? new CameraSource(DepzSdk.FindCamera(camera.Length > 0 ? camera : null))
        : new MkvSource(recording, ReplayMode.EveryFrame, pacePlayback: false);
    using var pipeline = new Pipeline(source, new Stage[] { new DepthStage(inference) },
        new PipelineConfig { Streams = Streams.Disparity | Streams.Depth, OutputDropPolicy = DropPolicy.Block });
    pipeline.Start();
    while (written < frames)
    {
        using var frame = pipeline.Get(TimeSpan.FromSeconds(10));
        if (frame == null)
        {
            if (pipeline.LastError is { } err) Console.Error.WriteLine($"pipeline: {err.Code.Value()} ({err.Message})");
            break;
        }
        var (what, unit, image) = frame.Depth is { } d ? ("depth", " m", d) : ("disparity", " px", frame.Disparity!);
        var path = Path.Combine(outDir, $"{what}_{frame.FrameNumber:000000}.pfm");
        WritePfm(path, image);
        var centre = image.Row<float>(image.Height / 2)[image.Width / 2];
        Console.WriteLine($"{path} {image.Width}x{image.Height}, centre {centre:F3}{unit}");
        written++;
    }
    pipeline.Stop();
}
catch (DepzException e)
{
    Console.Error.WriteLine($"failed: {e.Code.Value()} ({e.Message})");
}
Console.WriteLine($"{written} file(s) written");
return written > 0 ? 0 : 1;

// PFM: "Pf", width height, -1 (little endian), then the rows bottom up.
static void WritePfm(string path, ImageView image)
{
    using var f = File.Create(path);
    f.Write(Encoding.ASCII.GetBytes($"Pf\n{image.Width} {image.Height}\n-1.0\n"));
    for (var y = image.Height - 1; y >= 0; y--) f.Write(image.Row(y).Slice(0, image.Width * sizeof(float)));
}

// The Lite Any Stereo V2 model and variant for this device class, from the SoC names in
// /proc/device-tree/compatible (none on a PC): M 640x384 (lite-any-stereo-m) on RK3588 /
// RK3582 / RK3576, S 480x288 on RK3568 / RK3566 / RK3562, S 320x192 on a Raspberry Pi,
// S 640x384 on a PC.
static (string Model, string Variant) DeviceModel()
{
    string soc;
    try { soc = File.ReadAllText("/proc/device-tree/compatible"); }
    catch (Exception) { soc = ""; }
    bool Has(params string[] names) => names.Any(soc.Contains);
    if (Has("rk3588", "rk3582", "rk3576")) return ("lite-any-stereo-m", "v2-m-640x384");
    if (Has("rk3568", "rk3566", "rk3562")) return ("lite-any-stereo", "v2-s-480x288");
    if (Has("raspberrypi")) return ("lite-any-stereo", "v2-s-320x192");
    return ("lite-any-stereo", "v2-s-640x384");
}
