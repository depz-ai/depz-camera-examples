// List the attached DEPZ cameras: serial, name, state and, for a usable one, its family and
// capture modes. Prints "<n> camera(s)" last; with no camera attached that is "0 camera(s)".
//   dotnet run --project ListCameras
using Depz.Camera.Sdk;

System.Globalization.CultureInfo.CurrentCulture = System.Globalization.CultureInfo.InvariantCulture;  // "1.5", never "1,5"

Console.WriteLine($"DEPZ SDK {DepzSdk.Version}");
var cameras = DepzSdk.ScanCameras();
foreach (var c in cameras)
{
    var state = c.State switch
    {
        CameraState.Usable => "usable",
        CameraState.NeedsUpdate => "needs_update",
        _ => "unusable",
    };
    var code = c.Code is { } e ? $" ({e.Value()})" : "";
    Console.WriteLine($"{Or(c.Serial)}  {Or(c.Name)}  {state}{code}");
    if (c.Camera is not { } cam) continue;          // not usable: nothing more to show
    using (cam)
    {
        Console.WriteLine($"    family {cam.CameraFamily}");
        foreach (var m in cam.Modes)
            Console.WriteLine($"    mode {m.Slug}{(m.IsDefault ? " (default)" : "")}");
    }
}
Console.WriteLine($"{cameras.Count} camera(s)");
return 0;

static string Or(string s) => s.Length > 0 ? s : "-";
