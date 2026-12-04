// Open a camera (or a recording) and pull rectified frames from a pipeline without stages:
// the frame number, the image size and when it was exposed.
//   dotnet run --project OpenFrames -- [--camera [SERIAL]] [--recording PATH] [--frames N]
// Prints "<n> frame(s)" last and fails when it got none.
using Depz.Camera.Sdk;

System.Globalization.CultureInfo.CurrentCulture = System.Globalization.CultureInfo.InvariantCulture;  // "1.5", never "1,5"

string? camera = null;
var recording = Path.Combine(AppContext.BaseDirectory, "sample_stereo.mkv");
var frames = 10;
for (var i = 0; i < args.Length; i++)
{
    switch (args[i])
    {
        case "--camera": camera = i + 1 < args.Length && !args[i + 1].StartsWith("-") ? args[++i] : ""; break;
        case "--recording": recording = args[++i]; break;
        case "--frames": frames = int.Parse(args[++i]); break;
        default: Console.Error.WriteLine("usage: OpenFrames [--camera [SERIAL]] [--recording PATH] [--frames N]"); return 2;
    }
}

var n = 0;
try
{
    // A live camera, or the recording with every frame as fast as it is read.
    FrameSource source = camera != null
        ? new CameraSource(DepzSdk.FindCamera(camera.Length > 0 ? camera : null))
        : new MkvSource(recording, ReplayMode.EveryFrame, pacePlayback: false);
    using var pipeline = new Pipeline(source, null, new PipelineConfig { Streams = Streams.Rectified });
    pipeline.Start();
    var si = pipeline.SourceInfo;
    Console.WriteLine($"source {Or(si.Name)} {Or(si.Serial)}: {si.Width}x{si.Height} @ {si.Fps:0.####} fps, live={si.IsLive}");
    while (n < frames)
    {
        using var frame = pipeline.Get(TimeSpan.FromSeconds(10));
        if (frame == null)                            // the end of the recording, or nothing for 10 s
        {
            if (pipeline.LastError is { } err) Console.Error.WriteLine($"pipeline: {err.Code.Value()} ({err.Message})");
            break;
        }
        var img = frame.RectifiedLeft ?? throw new DepzException(ErrorCode.Unavailable, "no rectified image");
        var when = frame.Timing is { } t ? $"{t.MidExposureNs} ns" : "no timing";
        Console.WriteLine($"frame {frame.FrameNumber}: rectified {img.Width}x{img.Height}, mid-exposure {when}");
        n++;
    }
    pipeline.Stop();
}
catch (DepzException e)
{
    Console.Error.WriteLine($"failed: {e.Code.Value()} ({e.Message})");
}
Console.WriteLine($"{n} frame(s)");
return n > 0 ? 0 : 1;

static string Or(string s) => s.Length > 0 ? s : "-";
