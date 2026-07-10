#ifndef FDTD_2D_H
#define FDTD_2D_H

#include <stdbool.h>

typedef struct {
  int x;
  int y;
  double amplitude;
  double frequency;
  double phase;
  double t_ramp;
} fdtd_2d_point_source;

typedef struct {
  int nx;
  int ny;
  int pml_size;
  int num_steps;
  int frame_skip;
  double dx;
  double c;
  double c_sq;
  double max_val;
  double dt;
  double *u;
  double *u_x;
  double *u_y;
  double *v_x;
  double *v_y;
  double *e_sig_x;
  double *e_sig_y;
  double *b_sig_x;
  double *b_sig_y;
  int num_sources;
  fdtd_2d_point_source *sources;
} fdtd_2d_grid_config;

bool fdtd_2d_grid_create(fdtd_2d_grid_config *config, const char *config_file);

void fdtd_2d_grid_destroy(fdtd_2d_grid_config *config);

void fdtd_2d_grid_update(fdtd_2d_grid_config *config, int step);

bool fdtd_2d_render_frame(fdtd_2d_grid_config *config);

#endif /* FDTD_2D_H */
