# Web page example

A small page without a framework: it opens a DEPZ stereo camera or a recording, shows the left picture and the depth map, and
reads the distance under the mouse. Everything is computed in the page. The pictures never leave it.

A browser is slower than the DEPZ application and shows fewer frames. For daily work take the
[application](https://depz.ai/developers/depth-cameras/viewer?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=web-example).

## Run

Node.js 22.12 or newer. In this folder:

```bash
npm install
npm run dev        # then open the address it prints, on this computer
```

**Play the sample recording** needs no camera. **Connect a camera** asks the browser for access to it.
The first start with depth loads the model (22 MB) and the runtime; the browser keeps the model.

`npm run build` writes the finished page into `dist/`. Serve it over https: a browser gives cameras only to a page from https or
from this computer (`localhost`). If your server sends a `Permissions-Policy` header, it must allow `camera=(self)`.

## Where it works

| To open | Browser |
|---|---|
| a DEPZ camera | Chrome, Edge and other browsers made from Chromium, on Linux |
| a DEPZ Varius (firmware 12 or newer), a Varius V (13), a Minima (5) or a Clarity (4) | Firefox on Linux too, with depth on the processor; for other cameras use Chrome or Chromium |
| a recording | Chrome and Firefox on Linux, Chrome and Edge on Windows, Chrome on Android |

No browser on a phone opens a camera; on an iPhone the page does not work at all.

"The graphics card" needs WebGPU. The SDK never takes another engine by itself; when WebGPU is missing, the page says so: choose the processor.

## The code

[src/main.ts](src/main.ts) is the whole program:

- `listCameras()` and `openCamera()` open a camera, `openRecording()` a file;
- `onProgress` is told what a start waits for: the camera, the model's download in bytes, its preparation, the first picture;
- `pipeline.onFrame` gets each frame: `left` and `right` are pictures (RGBA), `depth` is in metres, 0 where there is none;
- `pipeline.close()` stops it and lets the camera go;
- every failure is a `DepzError` with a stable `code`.

[vite.config.ts](vite.config.ts) has the two settings Vite needs for the SDK. The documentation:
[SDK for web pages](https://depz.ai/developers/depth-cameras/docs/web?utm_source=github&utm_medium=readme&utm_campaign=camera-sdk&utm_content=web-docs).
