#include "wavesim/fdtd_2d.h"

#ifdef _WIN32
#define _USE_MATH_DEFINES
#endif

#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

#include "libfyaml.h"
#include "wavesim/colormap.h"

#define IDX(i, j, NY) ((i) * NY + (j))

static int frame_count = 0;

bool fdtd_2d_grid_create(fdtd_2d_grid_config *config, const char *config_file) {
  bool success = false;
  struct fy_document *fyd = NULL;
  double *sigma_x = NULL;
  double *sigma_y = NULL;

  // Parse YAML from file
  fyd = fy_document_build_from_file(NULL, config_file);
  if (!fyd) {
    goto cleanup;
  }

  int count = fy_document_scanf(fyd,
                                "/grid_parameters/nx %d "
                                "/grid_parameters/ny %d "
                                "/grid_parameters/pml_size %d "
                                "/grid_parameters/frame_skip %d "
                                "/grid_parameters/dx %lf "
                                "/grid_parameters/c %lf "
                                "/grid_parameters/max_val %lf "
                                "/grid_parameters/num_steps %d ",
                                &config->nx, &config->ny, &config->pml_size,
                                &config->frame_skip, &config->dx, &config->c,
                                &config->max_val, &config->num_steps);
  if (count != 8) {
    printf("Failed to load all parameters from %s\n", config_file);
    goto cleanup;
  }

  config->c_sq = pow(config->c, 2);
  config->dt = config->dx / (2.0 * config->c);

  struct fy_node *source_node = fy_node_by_path(
      fy_document_root(fyd), "/point_sources", FY_NT, FYNWF_DONT_FOLLOW);
  if (source_node) {
    config->num_sources = fy_node_sequence_item_count(source_node);
  }
  if (config->num_sources == -1) {
    printf("Failed to load point sources from %s\n", config_file);
    goto cleanup;
  }

  // Allocate and initialize source array
  config->sources = (fdtd_2d_point_source *)malloc(
      config->num_sources * sizeof(fdtd_2d_point_source));
  for (int i = 0; i < config->num_sources; ++i) {
    fdtd_2d_point_source *source = &config->sources[i];
    struct fy_node *node = fy_node_sequence_get_by_index(source_node, i);
    int count =
        fy_node_scanf(node,
                      "/x %d "
                      "/y %d "
                      "/amplitude %lf "
                      "/frequency %lf "
                      "/phase %lf "
                      "/t_ramp %lf ",
                      &source->x, &source->y, &source->amplitude,
                      &source->frequency, &source->phase, &source->t_ramp);
    if (count != 6) {
      printf("Failed to load source parameters from source index %d in %s\n", i,
             config_file);
      goto cleanup;
    }
  }

  // Grid memory allocations
  const int GRID_SIZE = config->nx * config->ny;
  config->u = (double *)calloc(GRID_SIZE, sizeof(*(config->u)));
  config->u_x = (double *)calloc(GRID_SIZE, sizeof(*(config->u_x)));
  config->u_y = (double *)calloc(GRID_SIZE, sizeof(*(config->u_y)));
  config->v_x = (double *)calloc(GRID_SIZE, sizeof(*(config->v_x)));
  config->v_y = (double *)calloc(GRID_SIZE, sizeof(*(config->v_y)));

  sigma_x = (double *)calloc(config->nx, sizeof(double));
  sigma_y = (double *)calloc(config->ny, sizeof(double));
  config->e_sig_x = (double *)malloc(config->nx * sizeof(double));
  config->e_sig_y = (double *)malloc(config->ny * sizeof(double));
  config->b_sig_x = (double *)malloc(config->nx * sizeof(double));
  config->b_sig_y = (double *)malloc(config->ny * sizeof(double));

  // Pre-calculate PML profiles
  double R_0 = 1e-5;
  double m = 3.0;
  double sigma_max = ((m + 1.0) * config->c) /
                     (2.0 * config->pml_size * config->dx) * log(1.0 / R_0);

  for (int i = 0; i < config->nx; i++) {
    double d = 0.0;
    if (i < config->pml_size)
      d = (double)(config->pml_size - i) / config->pml_size;
    else if (i >= config->nx - config->pml_size)
      d = (double)(i - (config->nx - config->pml_size - 1)) / config->pml_size;
    double sig = sigma_max * pow(d, m);
    sigma_x[i] = sig;
    config->e_sig_x[i] = exp(-sig * config->dt);
    config->b_sig_x[i] = (sig > 0.0)
                             ? ((1.0 - config->e_sig_x[i]) / (sig * config->dx))
                             : (config->dt / config->dx);
  }
  for (int j = 0; j < config->ny; j++) {
    double d = 0.0;
    if (j < config->pml_size)
      d = (double)(config->pml_size - j) / config->pml_size;
    else if (j >= config->ny - config->pml_size)
      d = (double)(j - (config->ny - config->pml_size - 1)) / config->pml_size;
    double sig = sigma_max * pow(d, m);
    sigma_y[j] = sig;
    config->e_sig_y[j] = exp(-sig * config->dt);
    config->b_sig_y[j] = (sig > 0.0)
                             ? ((1.0 - config->e_sig_y[j]) / (sig * config->dx))
                             : (config->dt / config->dx);
  }
  success = true;

cleanup:
  free(sigma_x);
  free(sigma_y);
  fy_document_destroy(fyd);
  return success;
}

void fdtd_2d_grid_destroy(fdtd_2d_grid_config *config) {
  free(config->u);
  free(config->u_x);
  free(config->u_y);
  free(config->v_x);
  free(config->v_y);
  free(config->e_sig_x);
  free(config->e_sig_y);
  free(config->b_sig_x);
  free(config->b_sig_y);
  free(config->sources);
}

void fdtd_2d_grid_update(fdtd_2d_grid_config *config, int step) {
  int nx = config->nx;
  int ny = config->ny;
  double c_sq = config->c_sq;
  double dt = config->dt;
  double *u = config->u;
  double *u_x = config->u_x;
  double *u_y = config->u_y;
  double *v_x = config->v_x;
  double *v_y = config->v_y;

  double *e_sig_x = config->e_sig_x;
  double *e_sig_y = config->e_sig_y;
  double *b_sig_x = config->b_sig_x;
  double *b_sig_y = config->b_sig_y;

  double t = step * dt;

  // Need to declare index variables outside for scope to make MSVC OpenMP work
  int i, j;

  // Step A : Update Auxiliary Fields(v_x, v_y)
#pragma omp parallel for default(none) private(i, j) \
    shared(nx, ny, e_sig_x, b_sig_x, e_sig_y, b_sig_y, v_x, v_y, u)
  for (i = 0; i < nx - 1; ++i) {
    double ex = e_sig_x[i];
    double bx = b_sig_x[i];
    for (j = 0; j < ny - 1; ++j) {
      int idx = IDX(i, j, ny);
      v_x[idx] = ex * v_x[idx] + bx * (u[IDX(i + 1, j, ny)] - u[idx]);
      v_y[idx] =
          e_sig_y[j] * v_y[idx] + b_sig_y[j] * (u[IDX(i, j + 1, ny)] - u[idx]);
    }
  }

  // Step B: Update Scalar Fields (u_x, u_y) and Recombine
#pragma omp parallel for default(none) private(i, j)                        \
    shared(nx, ny, c_sq, e_sig_x, b_sig_x, e_sig_y, b_sig_y, v_x, v_y, u_x, \
               u_y, u)
  for (i = 1; i < nx; ++i) {
    double ex = e_sig_x[i];
    double bx = b_sig_x[i];
    for (j = 1; j < ny; ++j) {
      int idx = IDX(i, j, ny);
      u_x[idx] =
          ex * u_x[idx] + c_sq * bx * (v_x[idx] - v_x[IDX(i - 1, j, ny)]);
      u_y[idx] = e_sig_y[j] * u_y[idx] +
                 c_sq * b_sig_y[j] * (v_y[idx] - v_y[IDX(i, j - 1, ny)]);
      u[idx] = u_x[idx] + u_y[idx];
    }
  }

  // Step C: Source Injection
  for (i = 0; i < config->num_sources; ++i) {
    const fdtd_2d_point_source source = config->sources[i];
    double ramp =
        (t < source.t_ramp)
            ? exp(-pow((t - source.t_ramp) / (source.t_ramp / 3.0), 2))
            : 1.0;

    double source_val = source.amplitude * ramp *
                        sin(2.0 * M_PI * source.frequency * t + source.phase);
    u_x[IDX(source.x, source.y, ny)] += 0.5 * source_val * dt;
    u_y[IDX(source.x, source.y, ny)] += 0.5 * source_val * dt;
    u[IDX(source.x, source.y, ny)] =
        u_x[IDX(source.x, source.y, ny)] + u_y[IDX(source.x, source.y, ny)];
  }
}

bool fdtd_2d_render_frame(fdtd_2d_grid_config *config) {
  char filename[64];

  snprintf(filename, sizeof(filename), "output_frames/frame_%04d.ppm",
           frame_count);
  FILE *file = fopen(filename, "wb");
  if (!file) {
    printf("Failed to open %s\n", filename);
    return false;
  }

  rgb_t *scanline = (rgb_t *)malloc(config->nx * sizeof(rgb_t));

  if (!scanline) {
    printf("Failed to allocate scanline\n");
    return false;
  }

  fprintf(file, "P6\n%d %d\n255\n", config->nx, config->ny);

  for (int i = 0; i < config->ny; ++i) {
    for (int j = 0; j < config->nx; ++j) {
      scanline[j] = cmap(config->u[IDX(j, i, config->ny)], config->max_val);
    }
    fwrite(scanline, config->nx * sizeof(rgb_t), 1, file);
  }

  free(scanline);
  fclose(file);
  ++frame_count;
  return true;
}
