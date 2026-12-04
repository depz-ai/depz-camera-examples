// Replay a recording: open the .mkv as a source, say what camera recorded it, and read every
// raw frame to the end (no pipeline, no rectification).
//   dotnet run --project ReplayRecording -- [PATH]
// Prints "<n> frame(s)" last and fails when it read none.
using Depz.Camera.Sdk;

System.Globalization.CultureInfo.CurrentCulture = System.Globalization.CultureInfo.InvariantCulture;  // "1.5", never "1,5"

var path = args.Length > 0 ? args[0] : Path.Combine(AppContext.BaseDirectory, "sample_stereo.mkv");
long n = 0, firstUs = -1, lastUs = -1;
try
{
    using var source = new MkvSource(path, ReplayMode.EveryFrame, pacePlayback: false);
    var si = source.Open();
    Console.WriteLine($"recorded by {Or(si.Name)} {Or(si.Serial)}: {si.Width}x{si.Height}, {si.Fps:0.####} fps");
    while (true)
    {
        using var raw = source.Grab(TimeSpan.FromSeconds(5));
        if (raw == null)
        {
            if (source.AtEof) break;                  // the end, not a timeout
            throw new DepzException(ErrorCode.Timeout, "no frame within 5 s");
        }
        if (firstUs < 0) firstUs = raw.PtsUs;
        lastUs = raw.PtsUs;
        n++;
    }
    source.Close();
}
catch (DepzException e)
{
    Console.Error.WriteLine($"failed: {e.Code.Value()} ({e.Message})");
}
if (n > 0) Console.WriteLine($"first frame at {firstUs} us, last at {lastUs} us");
Console.WriteLine($"{n} frame(s)");
return n > 0 ? 0 : 1;

static string Or(string s) => s.Length > 0 ? s : "-";
