/* Thread-safety test for the front end (issue #359).
 *
 * A small file is written through one handle -- a numerical attribute, a
 * numerical dataset and a string dataset -- then that handle is shared by
 * four threads which read all of it 50 times each and check every value.
 * The string dataset is there on purpose: nucleus_label is read by picking
 * its fields out of the file content one at a time, and a process-wide
 * tokenizer would corrupt that even with the handle locked.
 *
 * This file is not a test on its own: it is #included by tests/threads_text.c,
 * tests/threads_hdf5.c and tests/threads_memory.c, the way io_num.c is
 * included by its back-end wrappers. The wrapper supplies TEST_BACKEND,
 * TREXIO_FILE and RM_COMMAND_RESULT (tests/test_macros.h) and
 * THREADS_REOPEN_MODE, the mode the handle is reopened in after the write.
 */

#ifndef THREADS_REOPEN_MODE
#error "THREADS_REOPEN_MODE must be defined by the wrapper (tests/threads_*.c)"
#endif

#include <math.h>
#include <stdio.h>
#include <string.h>

/* The library uses no thread API on Windows, only a SRWLOCK, and CMake's
   find_package(Threads) provides nothing there: this test gets its own thin
   layer over CreateThread. */
#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#endif

#define THREADS_N_THREADS   4
#define THREADS_N_ITER      50
#define THREADS_NUM         12
#define THREADS_MAX_STR_LEN 4

/* Written once, expected by every thread. Distinct symbols, so that a
   tokenizing bug that shuffles the lines is caught. */
static const char* threads_label[THREADS_NUM] = {
  "H", "He", "Li", "Be", "B", "C", "N", "O", "F", "Ne", "Na", "Mg"
};

typedef struct {
  trexio_t* file;
  int failures;
} threads_arg_t;

static void threads_fill_coord (double* const coord) {
  for (int i=0; i < 3*THREADS_NUM; i++) coord[i] = 0.5 * (double) (i+1);
}

/* Exact double comparison trips -Werror=float-equal; compare within a tol. */
static int threads_coord_ok (const double* const coord) {
  for (int i=0; i < 3*THREADS_NUM; i++) {
    if (fabs(coord[i] - 0.5 * (double) (i+1)) > 1e-12) return 0;
  }
  return 1;
}

/* A failed call or a wrong value must fail the test: the thread reports it and
   leaves, main counts the failures. */
#define THREADS_CHECK_RC(a, iter, rc, what) do {                           \
  if ((rc) != TREXIO_SUCCESS) {                                            \
    printf("threads: iteration %d: %s: %s\n", (iter), (what),              \
           trexio_string_of_error(rc));                                    \
    (a)->failures = 1;                                                     \
    return NULL;                                                           \
  }                                                                        \
} while (0)

#define THREADS_CHECK_VALUE(a, iter, cond, what) do {                      \
  if (!(cond)) {                                                           \
    printf("threads: iteration %d: wrong %s\n", (iter), (what));           \
    (a)->failures = 1;                                                     \
    return NULL;                                                           \
  }                                                                        \
} while (0)

static void* threads_read (void* arg) {

/* Read the whole file through the shared handle and check every value. */

  threads_arg_t* const a = (threads_arg_t*) arg;
  trexio_exit_code rc;

  char label_buf[THREADS_NUM][THREADS_MAX_STR_LEN+1];
  char* label[THREADS_NUM];
  double coord[3*THREADS_NUM];

  for (int i=0; i < THREADS_NUM; i++) label[i] = label_buf[i];

  for (int iter=0; iter < THREADS_N_ITER; iter++) {

    int32_t num = 0;
    rc = trexio_read_nucleus_num(a->file, &num);
    THREADS_CHECK_RC(a, iter, rc, "trexio_read_nucleus_num");
    THREADS_CHECK_VALUE(a, iter, num == THREADS_NUM, "nucleus_num");

    memset(coord, 0, 3*THREADS_NUM*sizeof(double));
    rc = trexio_read_nucleus_coord(a->file, coord);
    THREADS_CHECK_RC(a, iter, rc, "trexio_read_nucleus_coord");
    THREADS_CHECK_VALUE(a, iter, threads_coord_ok(coord), "nucleus_coord");

    for (int i=0; i < THREADS_NUM; i++) label_buf[i][0] = '\0';
    rc = trexio_read_nucleus_label(a->file, label, THREADS_MAX_STR_LEN);
    THREADS_CHECK_RC(a, iter, rc, "trexio_read_nucleus_label");
    for (int i=0; i < THREADS_NUM; i++) {
      THREADS_CHECK_VALUE(a, iter, strcmp(label[i], threads_label[i]) == 0,
                          "nucleus_label");
    }
  }

  return NULL;
}

/* CreateThread wants a DWORD WINAPI function, i.e. __stdcall on 32-bit MinGW,
   while threads_read keeps the portable void* (void*) signature: the shim is
   what makes the call well defined, not a cast of the function pointer. */
#ifdef _WIN32
static DWORD WINAPI threads_read_win32 (LPVOID arg) {
  (void) threads_read(arg);
  return 0;
}
#endif

int main(void) {

/*============== Test launcher ================*/

  trexio_exit_code rc;
  threads_arg_t args[THREADS_N_THREADS];
#ifdef _WIN32
  HANDLE thread[THREADS_N_THREADS];
#else
  pthread_t thread[THREADS_N_THREADS];
#endif
  int failures = 0;

  /* a file left behind by an interrupted run would be written on top of */
  if (RM_COMMAND_RESULT != 0) {
    printf("threads: cannot clean up %s\n", TREXIO_FILE);
    return 1;
  }

  double coord[3*THREADS_NUM];
  threads_fill_coord(coord);

  /* ---- write the file through a single handle ---- */
  trexio_t* file = trexio_open(TREXIO_FILE, 'w', TEST_BACKEND, &rc);
  if (file == NULL || rc != TREXIO_SUCCESS) {
    printf("threads: cannot open %s: %s\n", TREXIO_FILE,
           trexio_string_of_error(rc));
    return 1;
  }

  rc = trexio_write_nucleus_num(file, THREADS_NUM);
  if (rc == TREXIO_SUCCESS) rc = trexio_write_nucleus_coord(file, coord);
  if (rc == TREXIO_SUCCESS) rc = trexio_write_nucleus_label(file, threads_label,
                                                            THREADS_MAX_STR_LEN);
  if (rc != TREXIO_SUCCESS) {
    printf("threads: cannot write into %s: %s\n", TREXIO_FILE,
           trexio_string_of_error(rc));
    return 1;
  }

  /* The two disk back ends read from the file, so the writer is closed and
     the file reopened in read mode. A memory file lives in its handle and
     trexio_open only accepts 'w' for that back end, so the handle is kept. */
  if (THREADS_REOPEN_MODE == 'r') {
    rc = trexio_close(file);
    if (rc != TREXIO_SUCCESS) {
      printf("threads: cannot close %s after writing: %s\n", TREXIO_FILE,
             trexio_string_of_error(rc));
      return 1;
    }
    file = trexio_open(TREXIO_FILE, THREADS_REOPEN_MODE, TEST_BACKEND, &rc);
    if (file == NULL || rc != TREXIO_SUCCESS) {
      printf("threads: cannot reopen %s: %s\n", TREXIO_FILE,
             trexio_string_of_error(rc));
      return 1;
    }
  }

  /* ---- read it from four threads through that one handle ---- */
  for (int i=0; i < THREADS_N_THREADS; i++) {
    args[i].file = file;
    args[i].failures = 0;
#ifdef _WIN32
    thread[i] = CreateThread(NULL, 0, threads_read_win32, &(args[i]), 0, NULL);
    if (thread[i] == NULL) {
      printf("threads: cannot create thread %d\n", i);
      return 1;
    }
#else
    if (pthread_create(&(thread[i]), NULL, threads_read, &(args[i])) != 0) {
      printf("threads: cannot create thread %d\n", i);
      return 1;
    }
#endif
  }

  for (int i=0; i < THREADS_N_THREADS; i++) {
#ifdef _WIN32
    /* the handle is closed whether the wait succeeded or not */
    if (WaitForSingleObject(thread[i], INFINITE) != WAIT_OBJECT_0) {
      printf("threads: cannot join thread %d\n", i);
      CloseHandle(thread[i]);
      ++failures;
      continue;
    }
    CloseHandle(thread[i]);
#else
    if (pthread_join(thread[i], NULL) != 0) {
      printf("threads: cannot join thread %d\n", i);
      ++failures;
      continue;
    }
#endif
    failures += args[i].failures;
  }

  /* the handle is closed only once no thread uses it any more */
  rc = trexio_close(file);
  if (rc != TREXIO_SUCCESS) {
    printf("threads: cannot close %s: %s\n", TREXIO_FILE,
           trexio_string_of_error(rc));
    ++failures;
  }

  if (RM_COMMAND_RESULT != 0) {
    printf("threads: cannot clean up %s\n", TREXIO_FILE);
    ++failures;
  }

/*================= END OF TEST ==================*/

  if (failures == 0) {
    printf("threads: %d threads x %d iterations, all checks passed\n",
           THREADS_N_THREADS, THREADS_N_ITER);
    return 0;
  }
  printf("threads: %d failures\n", failures);
  return 1;
}
