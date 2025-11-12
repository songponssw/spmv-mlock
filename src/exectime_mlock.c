#include <libgen.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conversions.h"
#include "mmio.h"
#include "spmv.h"
#include "utils.h"

#include <sys/time.h>
#include <threads.h>
#include <time.h>

#include <sys/mman.h>

#define OUTER_MAX 10

int main(int argc, char *argv[]) {
  // Variables For read matrix market
  FILE *f;
  int M, N, nz, inner, inner_max, outer_max;
  int i, *row, *col;
  double *coo_val;

  /*
   *
   * Read Input matrix
   *
   */
  if (argc < 2) {
    fprintf(stderr, "Usage: %s [mm filename]\n", argv[0]);
    exit(1);
  } else {
    if ((f = fopen(argv[1], "r")) == NULL) {
      fprintf(stderr, "File Not Found\n");
      exit(1);
    }
  }
  get_matrix_market(f, &M, &N, &nz, &row, &col, &coo_val);

  // Time constants
  struct timeval sstart_day, sstop_day;
  time_t t_val = 0;
  time_t csr_conv = 0;
  time_t target_conv = 0;
  double exec_arr[OUTER_MAX];

  // Variable for CSR and other formats
  int *row_ptr, *colind;
  double *val;

  // Create Vector
  double *x, *y;
  x = (double *)malloc(N * sizeof(double));
  // x = mmap(NULL, N*sizeof(double), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  y = (double *)calloc(N, sizeof(double));
  init_arr(N, x);

  // Inner loop configuration
  inner_max = 2000;
  if (nz > 1000000) {
    inner_max = 1;
  } else if (nz > 100000) {
    inner_max = 10;
  } else if (nz > 50000) {
    inner_max = 20;
  } else if (nz > 20000) {
    inner_max = 50;
  } else if (nz > 5000) {
    inner_max = 200;
  } else if (nz > 500) {
    inner_max = 2000;
  } else {
    fprintf(stderr, "matrices nz < 500\n");
    return 0;
  }

#ifdef PRINT
  inner_max = 1;
#endif

  gettimeofday(&sstart_day, NULL);
  coo_csr(nz, N, row, col, coo_val, &row_ptr, &colind, &val);
  gettimeofday(&sstop_day, NULL);
  csr_conv = (double)((sstop_day.tv_sec * 1e6) + sstop_day.tv_usec) -
             ((sstart_day.tv_sec * 1e6) + sstart_day.tv_usec);

  mlock(x, N*sizeof(double));
  for (i = 0; i < OUTER_MAX; i++) {
    for (int k = 0; k < 100; k++) {
      spmv_csr(row_ptr, colind, val, N, x, y);
    }
    zero_arr(N, y);

    gettimeofday(&sstart_day, NULL);
    for (inner = 0; inner < inner_max; inner++) {
      spmv_csr(row_ptr, colind, val, N, x, y);
    }
    gettimeofday(&sstop_day, NULL);


    t_val = ((sstop_day.tv_sec * 1e6 + sstop_day.tv_usec) -
             (sstart_day.tv_sec * 1e6 + sstart_day.tv_usec));
    exec_arr[i] = (double)(t_val);
  }
  munlock(x, N*sizeof(double));
/**
 *
 * Print Result of an experiment
 * Format: r0,r1,..,csr_conv,tar_conv,inner,outer
 **/
#ifndef PRINT
  for (int k = 0; k < OUTER_MAX; k++) {
    printf("%g,", (double)(exec_arr[k])); // in usec
  }
  printf("%g,", (double)(csr_conv / 1e6));    // in sec
  printf("%g,", (double)(target_conv / 1e6)); // in sec
  printf("%g,", (double)inner_max);
  printf("%g", (double)OUTER_MAX);
#endif

/**
 *
 * Print Y Result for correctness
 *
 **/
#ifdef PRINT
  for (i = 0; i < N; i++) {
    printf("%f\t%f\n", y[i], x[i]);
  }
#endif

  return 0;
}
