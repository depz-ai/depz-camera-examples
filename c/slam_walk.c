/* SLAM: where the camera is, the path it took and a map of the place. Prints
 * the camera's position and how many pictures were left out.
 *
 *   slam_walk [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]
 *
 * SLAM is a library of its own, libdepz_slam: depz-slam-native-<version>-<platform>
 * of the SDK's release, unpacked over the SDK's archive (c/README.md).
 *
 * On a computer that is too slow for the camera SLAM leaves pictures out, and the path
 * suffers from it. A live walk therefore prints the share of the last 5 seconds. What
 * helps: a lower frame rate, closing other programs. A recording is read frame by
 * frame here, so nothing is left out, however slow the computer.
 *
 * Without --camera it reads a recording (default: the sample of this repository).
 * --map goes on in a saved map. Prints "<n> pose(s)" last and fails when it got none.
 */
#define _POSIX_C_SOURCE 200809L /* nanosleep */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <depz/depz.h>
#include <depz/slam.h>

#ifndef DEPZ_EXAMPLES_SAMPLE
#define DEPZ_EXAMPLES_SAMPLE "data/sample_stereo.mkv"
#endif

/* The ready set EXPOSURE_LOW_BLUR of depz.hpp: at most 10 ms, more gain. */
#define LOW_BLUR                                                                  \
  "{\"auto_exposure\": 3, \"exposure_min_ms\": 0, \"exposure_max_ms\": 10, "      \
  "\"gain_min\": 0, \"gain_max\": 95, \"exposure_priority\": 1}"

static depz_status fail(const char *what, depz_status status) {
  depz_error_t e;
  memset(&e, 0, sizeof e);
  e.struct_size = (uint32_t)sizeof e;
  depz_last_error(&e);
  fprintf(stderr, "%s: %s (%s)\n", what, depz_status_name(status), e.message);
  return status;
}

static const char *state_name(depz_slam_state state) {
  static const char *const names[] = {"waiting", "looking", "tracking", "lost", "no_depth", "stopped", "failed"};
  return state >= 0 && state < (int)(sizeof names / sizeof names[0]) ? names[state] : "?";
}

static depz_status now(const depz_slam_session *slam, depz_slam_session_status_t *s) {
  memset(s, 0, sizeof *s);
  s->struct_size = (uint32_t)sizeof *s;
  return depz_slam_session_status(slam, s);
}

/* camera_from_world takes a point of the world into the camera's axes, so the camera is
 * at -R^T t: x right, y down, z forward. */
static void tell(const depz_slam_session_status_t *s, long long skipped, long long total) {
  const double *m = s->camera_from_world;
  double at[3];
  int k;
  for (k = 0; k < 3; k++) at[k] = -(m[k] * m[3] + m[4 + k] * m[7] + m[8 + k] * m[11]);
  printf("%s: x %.2f y %.2f z %.2f m, left out %lld of the last %lld pictures\n", state_name(s->state), at[0], at[1],
         at[2], skipped, total);
}

/* The source hands its frames over by itself; ask for the status as often as you like. */
static depz_status walk_live(depz_slam_session *slam, double seconds) {
  enum { KEEP = 11 }; /* every half second: 5 seconds */
  const struct timespec half_second = {0, 500000000L};
  long long taken[KEEP], left[KEEP];
  int n;
  for (n = 0; n < (int)(seconds * 2); n++) {
    depz_slam_session_status_t s;
    depz_status st;
    int oldest = n < KEEP ? 0 : (n + 1) % KEEP;
    long long skipped;
    nanosleep(&half_second, NULL);
    if ((st = now(slam, &s)) != DEPZ_OK) return st;
    if (s.state == DEPZ_SLAM_FAILED) break;
    taken[n % KEEP] = s.frames_taken;
    left[n % KEEP] = s.frames_skipped;
    skipped = left[n % KEEP] - left[oldest];
    tell(&s, skipped, taken[n % KEEP] - taken[oldest] + skipped);
  }
  return DEPZ_OK;
}

static depz_status walk_recording(depz_source *src, depz_slam_session *slam) {
  long long n = 0;
  for (;;) {
    depz_frame *f = NULL;
    depz_slam_session_status_t s;
    depz_status st = depz_source_grab(src, -1, &f);
    if (st == DEPZ_E_END_OF_STREAM) return DEPZ_OK;
    if (st != DEPZ_OK) return st;
    st = depz_slam_session_feed(slam, f);
    depz_frame_release(f);
    if (st != DEPZ_OK) return st;
    if (++n % 10 == 0) {
      if ((st = now(slam, &s)) != DEPZ_OK) return st;
      tell(&s, (long long)s.frames_skipped, (long long)(s.frames_taken + s.frames_skipped));
    }
  }
}

int main(int argc, char **argv) {
  const char *camera = NULL, *recording = DEPZ_EXAMPLES_SAMPLE, *map = NULL, *save = NULL;
  double seconds = 30;
  long long poses = 0;
  depz_context *ctx = NULL;
  depz_source *src = NULL;
  depz_slam_session *slam = NULL;
  depz_slam_session_options_t so;
  depz_slam_session_status_t s;
  depz_status st;
  int i;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--camera") == 0)
      camera = (i + 1 < argc && argv[i + 1][0] != '-') ? argv[++i] : "";
    else if (strcmp(argv[i], "--recording") == 0 && i + 1 < argc)
      recording = argv[++i];
    else if (strcmp(argv[i], "--seconds") == 0 && i + 1 < argc)
      seconds = atof(argv[++i]);
    else if (strcmp(argv[i], "--map") == 0 && i + 1 < argc)
      map = argv[++i];
    else if (strcmp(argv[i], "--save") == 0 && i + 1 < argc)
      save = argv[++i];
    else {
      fprintf(stderr, "usage: %s [--camera [SERIAL]] [--recording PATH] [--seconds N] [--map PATH] [--save PATH]\n",
              argv[0]);
      return 2;
    }
  }

  if ((st = depz_context_create(NULL, &ctx)) != DEPZ_OK) {
    fail("context", st);
    goto done;
  }
  if (camera != NULL) {
    depz_camera *cam = NULL;
    st = depz_find_camera(ctx, camera[0] ? camera : NULL, &cam);
    if (st == DEPZ_OK) st = depz_source_create_camera(cam, NULL, 0, 0, &src);
    depz_camera_release(cam); /* the source keeps what it needs */
    /* a camera that moves wants short exposures */
    if (st == DEPZ_OK) st = depz_source_set_initial_controls_json(src, LOW_BLUR);
  } else {
    depz_replay_options_t ro;
    depz_replay_options_init(&ro);
    ro.replay_mode = DEPZ_REPLAY_EVERY_FRAME;
    ro.pace_playback = DEPZ_SWITCH_OFF;
    st = depz_source_create_recording(ctx, recording, &ro, &src);
  }
  if (st != DEPZ_OK) {
    fail("source", st);
    goto done;
  }
  depz_slam_session_options_init(&so);
  so.map_path = map;
  if ((st = depz_slam_session_create(src, &so, &slam)) != DEPZ_OK) {
    fail("SLAM", st);
    goto done;
  }
  if ((st = depz_source_open(src)) != DEPZ_OK) {
    fail("open", st);
    goto done;
  }
  st = camera != NULL ? walk_live(slam, seconds) : walk_recording(src, slam);
  if (st == DEPZ_OK) st = depz_slam_session_stop(slam);  /* the path and the map stay readable */
  if (st == DEPZ_OK) st = depz_slam_session_check(slam); /* what ended the walk by itself */
  if (st == DEPZ_OK) st = now(slam, &s);
  if (st == DEPZ_OK && save != NULL && (st = depz_slam_session_save_map(slam, save)) == DEPZ_OK)
    printf("map saved: %s\n", save);
  if (st != DEPZ_OK) {
    fail("walk", st);
    goto done;
  }
  poses = (long long)s.path_count;
  printf("%lld map point(s), left out %lld of %lld pictures\n", (long long)s.map_points_count,
         (long long)s.frames_skipped, (long long)(s.frames_taken + s.frames_skipped));

done:
  depz_slam_session_release(slam);
  depz_source_release(src);
  depz_context_release(ctx);
  printf("%lld pose(s)\n", poses);
  fflush(stdout); /* the last line reaches a pipe before the process ends */
  return poses > 0 ? 0 : 1;
}
