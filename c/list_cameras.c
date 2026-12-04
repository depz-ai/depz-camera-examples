/* List the attached DEPZ cameras: serial, name, state and, for a usable one,
 * its family and capture modes. Prints "<n> camera(s)" last; with no camera
 * attached that is "0 camera(s)" (exit 0).
 *
 *   list_cameras
 */
#include <stdio.h>

#include <depz/depz.h>

static int fail(const char *what) {
  depz_error_t e;
  memset(&e, 0, sizeof e);
  e.struct_size = (uint32_t)sizeof e;
  depz_last_error(&e);
  fprintf(stderr, "%s: %s (%s)\n", what, depz_status_name(e.code), e.message);
  return 1;
}

static const char *state_name(depz_camera_state s) {
  return s == DEPZ_CAMERA_USABLE ? "usable" : s == DEPZ_CAMERA_NEEDS_UPDATE ? "needs_update" : "unusable";
}

int main(void) {
  depz_context *ctx = NULL;
  depz_camera_list *list = NULL;
  size_t n = 0, i, m;
  int rc = 1;

  printf("DEPZ SDK %s\n", depz_version());
  if (depz_context_create(NULL, &ctx) != DEPZ_OK) return fail("context");
  if (depz_scan_cameras(ctx, &list) != DEPZ_OK || depz_camera_list_count(list, &n) != DEPZ_OK) {
    rc = fail("scan");
    goto done;
  }
  for (i = 0; i < n; i++) {
    depz_camera_status_t st;
    depz_camera *cam = NULL;
    depz_camera_info_t info;
    size_t modes = 0;
    memset(&st, 0, sizeof st);
    st.struct_size = (uint32_t)sizeof st;
    if (depz_camera_list_status(list, i, &st) != DEPZ_OK) {
      rc = fail("status");
      goto done;
    }
    printf("%s  %s  %s", st.serial[0] ? st.serial : "-", st.name[0] ? st.name : "-", state_name(st.state));
    if (st.code != DEPZ_OK) printf(" (%s)", depz_status_name(st.code));
    printf("\n");
    if (st.state != DEPZ_CAMERA_USABLE) continue; /* not usable: nothing more to show */
    if (depz_camera_list_camera(list, i, &cam) != DEPZ_OK) {
      rc = fail("camera");
      goto done;
    }
    memset(&info, 0, sizeof info);
    info.struct_size = (uint32_t)sizeof info;
    depz_camera_info(cam, &info);
    printf("    family %s\n", info.camera_family);
    depz_camera_mode_count(cam, &modes);
    for (m = 0; m < modes; m++) {
      depz_mode_t mode;
      memset(&mode, 0, sizeof mode);
      mode.struct_size = (uint32_t)sizeof mode;
      if (depz_camera_mode_at(cam, m, &mode) == DEPZ_OK)
        printf("    mode %s%s\n", mode.slug, mode.is_default ? " (default)" : "");
    }
    depz_camera_release(cam);
  }
  printf("%u camera(s)\n", (unsigned)n);
  rc = 0;

done:
  depz_camera_list_release(list);
  depz_context_release(ctx);
  fflush(stdout); /* the last line reaches a pipe before the process ends */
  return rc;
}
