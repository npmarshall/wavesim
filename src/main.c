#include <stdbool.h>
#include <stdio.h>

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#endif

#include "wavesim/fdtd_2d.h"

int main(int argc, char **argv) {
  int ret = -1;
  fdtd_2d_grid_config config;

  config.u = NULL;
  config.u_x = NULL;
  config.u_y = NULL;
  config.v_x = NULL;
  config.v_y = NULL;
  config.e_sig_x = NULL;
  config.e_sig_y = NULL;
  config.b_sig_x = NULL;
  config.b_sig_y = NULL;
  config.sources = NULL;

  if (argc < 2) {
    printf("No configuration file passed on command line.\n");
    goto cleanup;
  }

  bool success = fdtd_2d_grid_create(&config, argv[1]);
  if (!success) {
    goto cleanup;
  }

#ifdef _WIN32
  _mkdir("output_frames/");
#else
  mkdir("output_frames/", 0777);
#endif
  for (int i = 0; i < config.num_steps; ++i) {
    fdtd_2d_grid_update(&config, i);
    if (i % config.frame_skip == 0) {
      if (!fdtd_2d_render_frame(&config)) {
        goto cleanup;
      }
    }
  }

  ret = 0;

cleanup:
  fdtd_2d_grid_destroy(&config);
  return ret;
}
