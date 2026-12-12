/* The in-memory back end writes nothing to disk and trexio_open rejects the
   'r' mode for it, so this wrapper is self-contained: tests/test_macros.h only
   knows the TEXT and HDF5 back ends. The handle written in 'w' is the one the
   threads read from, and it is closed after the join. */

#include "trexio.h"

#define THREADS_REOPEN_MODE 'w'
#define TEST_BACKEND  TREXIO_MEMORY
#define TREXIO_FILE   "threads.mem"
#define RM_COMMAND_RESULT 0

#include "threads.c"
