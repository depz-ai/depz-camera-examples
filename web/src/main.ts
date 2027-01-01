// Depth in a web page: a DEPZ camera or a recording, the left picture, the depth map and the
// distance under the mouse. Everything is computed in this page; no picture leaves it.
import { DepzError, errorCodeName, listCameras, openCamera, openRecording, webgpuProblem } from "@depz/camera-sdk-web";
import type { EngineName, FloatMap, FramePacket, Picture, Pipeline, ProgressEvent } from "@depz/camera-sdk-web";

const $ = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const status = $("status"), distance = $("distance"), engine = $<HTMLSelectElement>("engine");
const leftCanvas = $<HTMLCanvasElement>("left"), depthCanvas = $<HTMLCanvasElement>("depth");

let pipeline: Pipeline | null = null;
let depth: FloatMap | null = null;
let runsOn = ""; // the engine of this start, in words
let mouse: { x: number; y: number } | null = null; // 0 to 1, on the depth map

function paint(canvas: HTMLCanvasElement, image: ImageData): void {
  if (canvas.width !== image.width || canvas.height !== image.height) {
    canvas.width = image.width;
    canvas.height = image.height;
  }
  canvas.getContext("2d")!.putImageData(image, 0, 0);
}

const paintPicture = (p: Picture): void => paint(leftCanvas, new ImageData(p.data, p.width, p.height));

/** Near is red, far is blue, from 0.3 m to 3 m; dark: no depth there. */
function paintDepth(d: FloatMap): void {
  const image = new ImageData(d.width, d.height);
  for (let i = 0; i < d.data.length; i++) {
    const metres = d.data[i], far = Math.min(1, Math.max(0, Math.log10(metres / 0.3)));
    image.data.set(metres > 0 ? [255 * (1 - far), 80, 255 * far, 255] : [13, 13, 13, 255], i * 4);
  }
  paint(depthCanvas, image);
}

function showDistance(): void {
  if (!depth || !mouse) return;
  const x = Math.min(depth.width - 1, Math.floor(mouse.x * depth.width));
  const y = Math.min(depth.height - 1, Math.floor(mouse.y * depth.height));
  const metres = depth.data[y * depth.width + x];
  distance.textContent = metres > 0 ? `${metres.toFixed(2)} m` : "no depth here";
}

function show(frame: FramePacket): void {
  if (frame.left) paintPicture(frame.left);
  if (!frame.depth) return;
  depth = frame.depth;
  paintDepth(frame.depth);
  showDistance();
  status.textContent = `Running on ${runsOn}: ${frame.milliseconds.total.toFixed(0)} ms for a frame`;
}

/** What went wrong: a stable code to act on, and a short line. */
const words = (e: unknown): string => (e instanceof DepzError ? `${errorCodeName(e.code)}: ${e.message}` : e instanceof Error ? e.message : String(e));

/** What a start waits for, in words. */
const steps: Partial<Record<ProgressEvent["step"], string>> = { camera: "Opening the camera.", prepare: "Preparing the depth model.", picture: "Waiting for the first picture." };
function waiting(e: ProgressEvent): string {
  if (e.step === "download" && e.done !== null && e.total) return `Loading the depth model: ${(e.done / 1e6).toFixed(0)} of ${(e.total / 1e6).toFixed(0)} MB`;
  return steps[e.step] ?? "Loading the depth model.";
}

function stop(): void {
  pipeline?.close(); // stops, and lets the camera go
  pipeline = depth = null;
}

async function start(open: (options: { method: "fast"; engine: EngineName; onProgress: (e: ProgressEvent) => void }) => Promise<Pipeline>): Promise<void> {
  stop();
  const buttons = document.querySelectorAll<HTMLButtonElement | HTMLInputElement>("button, input");
  buttons.forEach((b) => { b.disabled = true; }); // one start at a time
  try {
    const name = engine.value as EngineName;
    runsOn = engine.selectedOptions[0].text;
    // The SDK never takes another engine by itself: ask first, and say so.
    const problem = name === "webgpu" ? await webgpuProblem() : null;
    if (problem) throw new Error(`The graphics card cannot be used here (${problem}). Choose the processor.`);
    status.textContent = "Starting. The first time the depth model is loaded (22 MB).";
    pipeline = await open({ method: "fast", engine: name, onProgress: (e) => { status.textContent = waiting(e); } });
    pipeline.onFrame = show;
    pipeline.onEnd = (error) => { status.textContent = error ? words(error) : "The recording ended."; };
  } catch (e) {
    status.textContent = words(e);
  } finally {
    buttons.forEach((b) => { b.disabled = false; });
  }
}

const play = (bytes: File | Uint8Array): Promise<void> =>
  start(async (options) => {
    const p = await openRecording(bytes, { ...options, loop: true });
    p.play();
    return p;
  });

// From a click: the browser asks the person for the camera.
$("camera").onclick = () =>
  start(async (options) => {
    const [camera] = await listCameras();
    if (!camera) throw new Error("No DEPZ camera is connected, or this browser does not show it to web pages.");
    return openCamera(camera, options);
  });
$("sample").onclick = async () => play(new Uint8Array(await (await fetch(`${import.meta.env.BASE_URL}sample_stereo.mkv`)).arrayBuffer()));
$<HTMLInputElement>("file").onchange = (e) => {
  const file = (e.target as HTMLInputElement).files?.[0];
  if (file) void play(file);
};
$("stop").onclick = () => { stop(); status.textContent = "Stopped."; };
depthCanvas.onmousemove = (e) => { mouse = { x: e.offsetX / depthCanvas.clientWidth, y: e.offsetY / depthCanvas.clientHeight }; showDistance(); };
depthCanvas.onmouseleave = () => { mouse = null; distance.textContent = "-"; };
