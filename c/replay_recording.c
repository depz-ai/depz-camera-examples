/* Replay a recording: open the .mkv as a source, say what camera recorded it,
 * and read every raw frame to the end (no pipeline, no rectification).
 *
 *   replay_recording [PATH]
 *
 * Default PATH: the sample of this repository. Prints "<n> frame(s)" last and
 * fails when it read none.
 */
#include <stdio.h>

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

int main(int argc, char **argv) {
  const char *path = argc > 1 ? argv[1] : DEPZ_EXAMPLES_SAMPLE;
  depz_context *ctx = NULL;
  depz_source *src = NULL;
  depz_replay_options_t ro;
  depz_source_info_t si;
  long long n = 0, first_us = -1, last_us = -1;
  int rc = 1;

  if (depz_context_create(NULL, &ctx) != DEPZ_OK) return fail("context");
  depz_replay_options_init(&ro);
  ro.replay_mode = DEPZ_REPLAY_EVERY_FRAME; /* every frame, as fast as it is read */
  ro.pace_playback = DEPZ_SWITCH_OFF;
  if (depz_source_create_recording(ctx, path, &ro, &src) != DEPZ_OK) {
    rc = fail("recording");
    goto done;
  }
  if (depz_source_open(src) != DEPZ_OK) {
    rc = fail("open");
    goto done;
  }
  memset(&si, 0, sizeof si);
  si.struct_size = (uint32_t)sizeof si;
  if (depz_source_info(src, &si) == DEPZ_OK)
    printf("recorded by %s %s: %dx%d, %g fps\n", si.name[0] ? si.name : "-", si.serial[0] ? si.serial : "-",
           (int)si.width, (int)si.height, si.fps);

  for (;;) {
    depz_frame *f = NULL;
    depz_frame_info_t fi;
    depz_status s = depz_source_grab(src, 5000, &f);
    if (s == DEPZ_E_END_OF_STREAM) break; /* the end, not a timeout */
    if (s != DEPZ_OK) {
      fail("grab");
      break;
    }
    memset(&fi, 0, sizeof fi);
    fi.struct_size = (uint32_t)sizeof fi;
    depz_frame_info(f, &fi);
    if (first_us < 0) first_us = fi.pts_us;
    last_us = fi.pts_us;
    n++;
    depz_frame_release(f);
  }
  depz_source_close(src);
  if (n > 0) printf("first frame at %lld us, last at %lld us\n", first_us, last_us);
  printf("%lld frame(s)\n", n);
  rc = n > 0 ? 0 : 1;

done:
  depz_source_release(src);
  depz_context_release(ctx);
  fflush(stdout); /* the last line reaches a pipe before the process ends */
  return rc;
}
