// SLAM: where the camera is, the path it took and a map of the place. Prints the camera's
// position and how many pictures were left out.
//   dotnet run --project SlamWalk -- [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]
//
// On a computer that is too slow for the camera SLAM leaves pictures out, and the path suffers
// from it. A live walk therefore prints the share of the last 5 seconds. What helps: a lower
// frame rate, closing other programs. A recording is read frame by frame here, so nothing is
// left out, however slow the computer.
//
// --map goes on in a saved map. Prints "<n> pose(s)" last and fails when it got none.
using Depz.Camera.Sdk;
using Depz.Camera.Sdk.Slam;

System.Globalization.CultureInfo.CurrentCulture = System.Globalization.CultureInfo.InvariantCulture;  // "1.5", never "1,5"

string? camera = null, map = null, save = null;
var recording = Path.Combine(AppContext.BaseDirectory, "sample_stereo.mkv");
var seconds = 30.0;
for (var i = 0; i < args.Length; i++)
{
    switch (args[i])
    {
        case "--camera": camera = i + 1 < args.Length && !args[i + 1].StartsWith("-") ? args[++i] : ""; break;
        case "--recording" when i + 1 < args.Length: recording = args[++i]; break;
        case "--seconds" when i + 1 < args.Length: seconds = double.Parse(args[++i]); break;
        case "--map" when i + 1 < args.Length: map = args[++i]; break;
        case "--save" when i + 1 < args.Length: save = args[++i]; break;
        default:
            Console.Error.WriteLine("usage: SlamWalk [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]");
            return 2;
    }
}

long poses = 0;
try
{
    // A camera that moves wants short exposures; a recording is read frame by frame.
    using FrameSource source = camera != null
        ? new CameraSource(DepzSdk.FindCamera(camera.Length > 0 ? camera : null), initialControls: DepzSdk.ExposureLowBlur)
        : new MkvSource(recording, ReplayMode.EveryFrame, pacePlayback: false);
    using var slam = new SlamSession(source, mapPath: map);
    source.Open();
    if (camera != null)
        WalkLive(slam, TimeSpan.FromSeconds(seconds));
    else
        WalkRecording(slam, source);
    slam.Stop();                                      // the path and the map stay readable
    if (slam.Error is { } error) throw error;         // what ended the walk by itself
    var s = slam.Status();
    if (save != null)
    {
        slam.SaveMap(save);
        Console.WriteLine($"map saved: {save}");
    }
    Console.WriteLine($"{s.MapPointsCount} map point(s), left out {s.FramesSkipped} of {s.FramesTaken + s.FramesSkipped} pictures");
    poses = s.PathCount;
}
catch (DepzException e)
{
    Console.Error.WriteLine($"failed: {e.Code.Value()} ({e.Message})");
}
Console.WriteLine($"{poses} pose(s)");
return poses > 0 ? 0 : 1;

// The source hands its frames over by itself; ask for the status as often as you like.
static void WalkLive(SlamSession slam, TimeSpan time)
{
    var counts = new Queue<(long Taken, long Skipped)>();      // every half second
    var clock = System.Diagnostics.Stopwatch.StartNew();
    while (clock.Elapsed < time)
    {
        Thread.Sleep(500);
        var s = slam.Status();
        if (s.State == SlamState.Failed) return;
        counts.Enqueue((s.FramesTaken, s.FramesSkipped));
        if (counts.Count > 11) counts.Dequeue();               // 5 seconds
        var first = counts.Peek();
        var skipped = s.FramesSkipped - first.Skipped;
        Tell(s, skipped, s.FramesTaken - first.Taken + skipped);
    }
}

static void WalkRecording(SlamSession slam, FrameSource source)
{
    for (var n = 1; source.Grab() is { } raw; n++)             // null: the end
    {
        using (raw) slam.Feed(raw);
        if (n % 10 != 0) continue;
        var s = slam.Status();
        Tell(s, s.FramesSkipped, s.FramesTaken + s.FramesSkipped);
    }
}

// CameraFromWorld takes a point of the world into the camera's axes, so the camera is at
// -R^T t: x right, y down, z forward.
static void Tell(SlamStatus s, long skipped, long total)
{
    var m = s.CameraFromWorld;
    double At(int k) => -(m[k] * m[3] + m[4 + k] * m[7] + m[8 + k] * m[11]);
    Console.WriteLine($"{s.State}: x {At(0):F2} y {At(1):F2} z {At(2):F2} m, left out {skipped} of the last {total} pictures");
}
