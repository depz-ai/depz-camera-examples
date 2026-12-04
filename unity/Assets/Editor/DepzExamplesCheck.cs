// The batchmode check of this project (CI: the unity job of .github/workflows/examples.yml):
//   Unity -batchmode -nographics -projectPath unity -executeMethod DepzExamplesCheck.Run -logFile -
// Opens the package's sample scene and replays the examples' sample recording through the SDK
// (no camera): every frame to the end. Exit 0 when it read frames, else 1.
// The sample must already be in Assets/Samples (Package Manager > Samples > Live depth > Import,
// or CI copies it there from the package): a sample imported in this same call would have its
// MonoBehaviour compiled only after a domain reload.
using System;
using System.IO;
using System.Linq;
using Depz.Camera.Sdk;
using UnityEditor;
using UnityEditor.SceneManagement;
using UnityEngine;

public static class DepzExamplesCheck
{
    const string Package = "com.depz.camera-sdk";

    public static void Run()
    {
        var code = 1;
        try
        {
            Debug.Log($"DEPZ SDK {DepzSdk.Version}");

            // The package's sample, already in Assets/Samples: its scene opened.
            var samples = Path.Combine(Application.dataPath, "Samples");
            var scene = Directory.Exists(samples)
                ? Directory.GetFiles(samples, "LiveDepth.unity", SearchOption.AllDirectories).FirstOrDefault()
                : null;
            if (scene == null) throw new Exception($"the {Package} sample (Live depth) is not in Assets/Samples: import it first");
            scene = "Assets" + scene.Substring(Application.dataPath.Length).Replace('\\', '/');
            EditorSceneManager.OpenScene(scene);
            Debug.Log($"opened {scene}");

            // The SDK on the sample recording, as the ReplayRecording example does.
            var mkv = Path.GetFullPath(Path.Combine(Application.dataPath, "..", "..", "data", "sample_stereo.mkv"));
            using var source = new MkvSource(mkv, ReplayMode.EveryFrame, pacePlayback: false);
            var info = source.Open();
            long n = 0;
            while (true)
            {
                using var raw = source.Grab(TimeSpan.FromSeconds(5));
                if (raw == null) break;
                n++;
            }
            Debug.Log($"recorded by {info.Name} {info.Serial}: {n} frame(s), at the end: {source.AtEof}");
            code = n > 0 && source.AtEof ? 0 : 1;
        }
        catch (Exception e)
        {
            Debug.LogError($"DepzExamplesCheck failed: {e}");
        }
        EditorApplication.Exit(code);
    }
}
