import { defineConfig } from "vite";

export default defineConfig({
  // The sample recording of this repository is the page's one public file.
  publicDir: "../data",
  // The SDK starts a worker of its own and loads .wasm files that lie beside it.
  optimizeDeps: { exclude: ["@depz/camera-sdk-web"] },
  worker: { format: "es" },
  build: { target: "es2022" },
});
