/* Depth to disk: a pipeline with the depth stage on a camera or a recording;
 * each frame's depth (float32, metres, 0 = no depth) is written as a PFM file,
 * and the distance at the image centre is printed. Without a calibration that
 * gives depth the disparity is written instead (pixels).
 *
 *   depth_to_disk OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N]
 *                 [--model M] [--variant V] [--engine E]
 *
 * The model is the one for the device class (device_model: Lite Any Stereo V2
 * S 640x384 on a PC, M 640x384 (lite-any-stereo-m) on RK3588 / RK3582 / RK3576, S 480x288 on RK3568 /
 * RK3566 / RK3562, S 320x192 on a Raspberry Pi), downloaded on first use; 0.3.0
 * has no default model. "--model sgbm --variant 360x640" runs the classical
 * matcher (no download, no engine pack). Prints "<n> file(s) written" last and
 * fails when it wrote none. OUT_DIR is created when missing (every level).
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define make_dir(path) _mkdir(path)
#else
#include <sys/stat.h>
#define make_dir(path) mkdir(path, 0777)
#endif

#include <depz/depth.h> /* with inference.h and depz.h */

#ifndef DEPZ_EXAMPLES_SAMPLE
#define DEPZ_EXAMPLES_SAMPLE "data/sample_stereo.mkv"
#endif

/* The Lite Any Stereo V2 model and variant for this device class, from the SoC
 * names in /proc/device-tree/compatible (none on a PC). */
static void device_model(const char **model, const char **variant) {
  char soc[512] = {0};
  size_t n = 0, i;
  FILE *f = fopen("/proc/device-tree/compatible", "rb");
  if (f) {
    n = fread(soc, 1, sizeof soc - 1, f);
    fclose(f);
  }
  for (i = 0; i < n; i++) soc[i] = soc[i] ? soc[i] : ' '; /* NUL-separated names */
  if (strstr(soc, "rk3588") || strstr(soc, "rk3582") || strstr(soc, "rk3576"))
    *model = "lite-any-stereo-m", *variant = "v2-m-640x384";
  else if (strstr(soc, "rk3568") || strstr(soc, "rk3566") || strstr(soc, "rk3562"))
    *model = "lite-any-stereo", *variant = "v2-s-480x288";
  else if (strstr(soc, "raspberrypi"))
    *model = "lite-any-stereo", *variant = "v2-s-320x192";
  else
    *model = "lite-any-stereo", *variant = "v2-s-640x384";
}

static int fail(const char *what) {
  depz_error_t e;
  memset(&e, 0, sizeof e);
  e.struct_size = (uint32_t)sizeof e;
  depz_last_error(&e);
  fprintf(stderr, "%s: %s (%s)\n", what, depz_status_name(e.code), e.message);
  return 1;
}

static depz_status open_source(depz_context *ctx, const char *camera, const char *recording,
                               depz_source **out) {
  depz_camera *cam = NULL;
  depz_status s;
  if (camera == NULL) {
    depz_replay_options_t ro;
    depz_replay_options_init(&ro);
    ro.replay_mode = DEPZ_REPLAY_EVERY_FRAME;
    ro.pace_playback = DEPZ_SWITCH_OFF;
    return depz_source_create_recording(ctx, recording, &ro, out);
  }
  s = depz_find_camera(ctx, camera[0] ? camera : NULL, &cam);
  if (s != DEPZ_OK) return s;
  s = depz_source_create_camera(cam, NULL, 0, 0, out);
  depz_camera_release(cam);
  return s;
}

/* PFM: "Pf", width height, -1 (little endian), then the rows bottom up. */
static int write_pfm(const char *path, const depz_image_t *img) {
  FILE *f = fopen(path, "wb");
  int32_t y;
  if (f == NULL) return 0;
  fprintf(f, "Pf\n%d %d\n-1.0\n", (int)img->width, (int)img->height);
  for (y = img->height - 1; y >= 0; y--) {
    const char *row = (const char *)img->data + (size_t)y * (size_t)img->stride_bytes;
    if (fwrite(row, sizeof(float), (size_t)img->width, f) != (size_t)img->width) {
      fclose(f);
      return 0;
    }
  }
  return fclose(f) == 0;
}

/* OUT_DIR and every missing folder above it (mkdir -p); 1 on success. */
static int make_dirs(const char *dir) {
  char path[4096];
  size_t i, n = strlen(dir);
  if (n == 0 || n >= sizeof path) return 0;
  memcpy(path, dir, n + 1);
  for (i = 1; i <= n; i++) {
    if (path[i] == '/' || path[i] == '\\' || path[i] == '\0') {
      char c = path[i];
      if (path[i - 1] != ':' && path[i - 1] != '/' && path[i - 1] != '\\') { /* not "C:" nor "//" */
        path[i] = '\0';
        if (make_dir(path) != 0 && errno != EEXIST) return 0;
        path[i] = c;
      }
    }
  }
  return 1;
}

int main(int argc, char **argv) {
  const char *out_dir = NULL, *camera = NULL, *recording = DEPZ_EXAMPLES_SAMPLE;
  const char *model = NULL, *variant = NULL, *engine = NULL;
  int frames = 10, written = 0, i;
  depz_context *ctx = NULL;
  depz_source *src = NULL;
  depz_inference *inf = NULL;
  depz_stage *depth = NULL;
  depz_pipeline *p = NULL;
  depz_pipeline_config_t pc;
  int rc = 1;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--camera") == 0)
      camera = (i + 1 < argc && argv[i + 1][0] != '-') ? argv[++i] : "";
    else if (strcmp(argv[i], "--recording") == 0 && i + 1 < argc)
      recording = argv[++i];
    else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
      frames = atoi(argv[++i]);
    else if (strcmp(argv[i], "--model") == 0 && i + 1 < argc)
      model = argv[++i];
    else if (strcmp(argv[i], "--variant") == 0 && i + 1 < argc)
      variant = argv[++i];
    else if (strcmp(argv[i], "--engine") == 0 && i + 1 < argc)
      engine = argv[++i];
    else if (argv[i][0] != '-' && out_dir == NULL)
      out_dir = argv[i];
    else
      out_dir = NULL, i = argc; /* unknown: usage */
  }
  if (model == NULL) device_model(&model, &variant); /* no --model: the device class's */
  if (out_dir == NULL || variant == NULL) {
    fprintf(stderr,
            "usage: %s OUT_DIR [--camera [SERIAL]] [--recording PATH] [--frames N] [--model M] [--variant V] "
            "[--engine E]\n",
            argv[0]);
    return 2;
  }
  if (!make_dirs(out_dir)) {
    fprintf(stderr, "cannot create %s\n", out_dir);
    return 1;
  }

  if (depz_context_create(NULL, &ctx) != DEPZ_OK) return fail("context");
  { /* a neural model's files: downloaded once, then cached (sgbm has none) */
    int32_t cached = 1;
    if (depz_model_is_cached(ctx, model, variant, engine, 0, 0, &cached) == DEPZ_OK && !cached) {
      fprintf(stderr, "downloading %s %s...\n", model, variant);
      if (depz_model_download(ctx, model, variant, engine, 0, 0, NULL, NULL) != DEPZ_OK) {
        rc = fail("model download");
        goto done;
      }
    }
  }
  if (depz_inference_create(ctx, model, variant, engine, 0, 0, NULL, NULL, &inf) != DEPZ_OK) {
    rc = fail("model");
    goto done;
  }
  if (depz_depth_stage_create(inf, &depth) != DEPZ_OK) {
    rc = fail("depth stage");
    goto done;
  }
  if (open_source(ctx, camera, recording, &src) != DEPZ_OK) {
    rc = fail("source");
    goto done;
  }
  depz_pipeline_config_init(&pc);
  pc.streams = DEPZ_STREAM_DISPARITY | DEPZ_STREAM_DEPTH;
  pc.output_drop_policy = DEPZ_DROP_BLOCK; /* every frame reaches the disk */
  if (depz_pipeline_create(src, &depth, 1, &pc, &p) != DEPZ_OK) {
    rc = fail("pipeline");
    goto done;
  }
  if (depz_pipeline_start(p, NULL, NULL) != DEPZ_OK) {
    rc = fail("start");
    goto done;
  }

  while (written < frames) {
    depz_frame *f = NULL;
    depz_frame_info_t fi;
    depz_image_t img;
    const char *what = "depth", *unit = " m";
    char path[4096];
    depz_status s = depz_pipeline_get(p, 10000, &f);
    if (s == DEPZ_E_END_OF_STREAM) break;
    if (s != DEPZ_OK) {
      fail("frame");
      break;
    }
    memset(&fi, 0, sizeof fi);
    fi.struct_size = (uint32_t)sizeof fi;
    depz_frame_info(f, &fi);
    memset(&img, 0, sizeof img);
    img.struct_size = (uint32_t)sizeof img;
    if (depz_frame_image(f, DEPZ_IMAGE_DEPTH, &img) != DEPZ_OK) {
      what = "disparity", unit = " px"; /* no calibration that gives depth */
      if (depz_frame_image(f, DEPZ_IMAGE_DISPARITY, &img) != DEPZ_OK) {
        depz_frame_release(f);
        fail("disparity");
        break;
      }
    }
    snprintf(path, sizeof path, "%s/%s_%06lld.pfm", out_dir, what, (long long)fi.frame_number);
    if (!write_pfm(path, &img)) {
      fprintf(stderr, "cannot write %s\n", path);
      depz_frame_release(f);
      break;
    }
    {
      const float *row = (const float *)((const char *)img.data + (size_t)(img.height / 2) * (size_t)img.stride_bytes);
      printf("%s %dx%d, centre %.3f%s\n", path, (int)img.width, (int)img.height, row[img.width / 2], unit);
    }
    written++;
    depz_frame_release(f); /* img.data is invalid from here */
  }
  if (written == 0) { /* why: the pipeline's own last problem */
    depz_error_t pe;
    memset(&pe, 0, sizeof pe);
    pe.struct_size = (uint32_t)sizeof pe;
    if (depz_pipeline_last_error(p, &pe) == DEPZ_OK && pe.code != DEPZ_OK)
      fprintf(stderr, "pipeline: %s (%s)\n", depz_status_name(pe.code), pe.message);
  }
  depz_pipeline_stop(p);
  printf("%d file(s) written\n", written);
  rc = written > 0 ? 0 : 1;

done:
  depz_pipeline_release(p);
  depz_stage_release(depth);
  depz_inference_release(inf);
  depz_source_release(src);
  depz_context_release(ctx);
  fflush(stdout); /* the last line reaches a pipe before the process ends */
  return rc;
}
