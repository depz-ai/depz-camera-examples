/* Open a camera (or a recording) and pull rectified frames from a pipeline
 * without stages: the frame number, the image size and when it was exposed.
 *
 *   open_frames [--camera [SERIAL]] [--recording PATH] [--frames N]
 *
 * Without --camera it replays a recording (default: the sample of this
 * repository). Prints "<n> frame(s)" last and fails when it got none.
 */
#include <stdio.h>
#include <stdlib.h>

#include <depz/depz.h>

#ifndef DEPZ_EXAMPLES_SAMPLE
#define DEPZ_EXAMPLES_SAMPLE "data/sample_stereo.mkv"
#endif

static int fail(const char *what) {
  depz_error_t e;
  memset(&e, 0, sizeof e);
  e.struct_size = (uint32_t)sizeof e;
  depz_last_error(&e);
  fprintf(stderr, "%s: %s (%s)\n", what, depz_status_name(e.code), e.message);
  return 1;
}

/* A live camera when camera != NULL ("" = the first usable one), else the
 * recording, every frame of it as fast as it is read. */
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
  depz_camera_release(cam); /* the source keeps what it needs */
  return s;
}

int main(int argc, char **argv) {
  const char *camera = NULL, *recording = DEPZ_EXAMPLES_SAMPLE;
  int frames = 10, n = 0, i;
  depz_context *ctx = NULL;
  depz_source *src = NULL;
  depz_pipeline *p = NULL;
  depz_pipeline_config_t pc;
  depz_source_info_t si;
  int rc = 1;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--camera") == 0)
      camera = (i + 1 < argc && argv[i + 1][0] != '-') ? argv[++i] : "";
    else if (strcmp(argv[i], "--recording") == 0 && i + 1 < argc)
      recording = argv[++i];
    else if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc)
      frames = atoi(argv[++i]);
    else {
      fprintf(stderr, "usage: %s [--camera [SERIAL]] [--recording PATH] [--frames N]\n", argv[0]);
      return 2;
    }
  }

  if (depz_context_create(NULL, &ctx) != DEPZ_OK) return fail("context");
  if (open_source(ctx, camera, recording, &src) != DEPZ_OK) {
    rc = fail("source");
    goto done;
  }
  depz_pipeline_config_init(&pc);
  pc.streams = DEPZ_STREAM_RECTIFIED;
  if (depz_pipeline_create(src, NULL, 0, &pc, &p) != DEPZ_OK) {
    rc = fail("pipeline");
    goto done;
  }
  if (depz_pipeline_start(p, NULL, NULL) != DEPZ_OK) {
    rc = fail("start");
    goto done;
  }
  memset(&si, 0, sizeof si);
  si.struct_size = (uint32_t)sizeof si;
  if (depz_pipeline_source_info(p, &si) == DEPZ_OK)
    printf("source %s %s: %dx%d @ %g fps, live=%s\n", si.name[0] ? si.name : "-", si.serial[0] ? si.serial : "-",
           (int)si.width, (int)si.height, si.fps, si.is_live ? "True" : "False");

  while (n < frames) {
    depz_frame *f = NULL;
    depz_frame_info_t fi;
    depz_frame_timing_t ft;
    depz_image_t img;
    depz_status s = depz_pipeline_get(p, 10000, &f);
    if (s == DEPZ_E_END_OF_STREAM) break; /* the end of the recording */
    if (s != DEPZ_OK) {
      fail("frame");
      break;
    }
    memset(&fi, 0, sizeof fi);
    fi.struct_size = (uint32_t)sizeof fi;
    memset(&ft, 0, sizeof ft);
    ft.struct_size = (uint32_t)sizeof ft;
    memset(&img, 0, sizeof img);
    img.struct_size = (uint32_t)sizeof img;
    depz_frame_info(f, &fi);
    if (depz_frame_image(f, DEPZ_IMAGE_RECTIFIED_LEFT, &img) != DEPZ_OK) {
      depz_frame_release(f);
      fail("rectified image");
      break;
    }
    if (depz_frame_timing(f, &ft) == DEPZ_OK)
      printf("frame %lld: rectified %dx%d, mid-exposure %lld ns\n", (long long)fi.frame_number, (int)img.width,
             (int)img.height, (long long)ft.mid_exposure_ns);
    else /* a recording without timing */
      printf("frame %lld: rectified %dx%d, mid-exposure no timing\n", (long long)fi.frame_number, (int)img.width,
             (int)img.height);
    depz_frame_release(f); /* img.data is invalid from here */
    n++;
  }
  depz_pipeline_stop(p);
  printf("%d frame(s)\n", n);
  rc = n > 0 ? 0 : 1;

done:
  depz_pipeline_release(p);
  depz_source_release(src);
  depz_context_release(ctx);
  fflush(stdout); /* the last line reaches a pipe before the process ends */
  return rc;
}
