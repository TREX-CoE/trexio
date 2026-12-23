#include "trexio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

/* Creating a directory portably: the tests need a directory that is not a
 * TREXIO file, and the repository only wraps directory *removal*.
 * <sys/stat.h> is needed unconditionally, not only for mkdir():
 * test_path_exists() below uses stat() and struct stat everywhere. */
#include <sys/stat.h>
#if defined(_WIN32)
#include <direct.h>
#define TEST_MKDIR(path) _mkdir(path)
#else
#define TEST_MKDIR(path) mkdir(path, 0700)
#endif

#define TREXIO_VOID 	"non_existing_" TREXIO_FILE


/* Does the path exist on disk, whatever it is (file or directory)?
 * Asked of the file system, never of the library: the tests below assert about
 * the *absence* of files, and trexio_inquire would refuse a plain directory
 * once (#370) is fixed. */
static int test_path_exists (const char* path) {
  struct stat statbuf;
  return (stat(path, &statbuf) == 0);
}


static int test_open_w (const char* file_name, const back_end_t backend) {

/* Try to open the TREXIO file in 'write' mode */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'write' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  // close current session
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_open_r (const char* file_name, const back_end_t backend) {

/* Try to open the TREXIO file in 'read' mode */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'write' mode
  file = trexio_open(file_name, 'r', backend, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  // close current session
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_open_auto (const char* file_name) {

/* Try to open the TREXIO file in 'read' mode */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'write' mode
  file = trexio_open(file_name, 'r', TREXIO_AUTO, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  // check the get_backend interface
  rc = trexio_get_back_end(file, NULL);
  assert (rc == TREXIO_INVALID_ARG_2);

  // check the backend is correct
  back_end_t backend = TREXIO_AUTO;
  rc = trexio_get_back_end(file, &backend);
  assert (rc == TREXIO_SUCCESS);
  assert (backend == TEST_BACKEND);

  // close current session
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_open_auto_errors () {

/* Ensure TREXIO_AUTO fails with a non-existent file regardless of open mode.
 * TREXIO_AUTO detects an existing FILE or DIRECTORY on disk; there is nothing
 * to detect when the path does not exist, so it returns TREXIO_FILE_ERROR. */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // 'r' + non-existing path: nothing to detect -> TREXIO_FILE_ERROR
  file = trexio_open(TREXIO_VOID, 'r', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

  // 'w' + non-existing path: same reason -> TREXIO_FILE_ERROR
  file = trexio_open(TREXIO_VOID, 'w', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

  // 'u' + non-existing path: auto-detect still fails with no target
  file = trexio_open(TREXIO_VOID, 'u', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_open_auto_plain_directory () {

/* A TREXIO text file is a DIRECTORY that holds metadata.txt. A directory
 * holding no TREXIO data (here: one holding only an unrelated.txt file) is
 * therefore not a TREXIO file: TREXIO_AUTO must refuse it for every open mode
 * and leave it untouched -- no metadata.txt, no .lock, unrelated.txt intact.
 * An explicit TREXIO_TEXT request is the caller's call: 'r' on such a
 * directory is refused (no .lock written), while 'w' keeps adopting the
 * existing directory, so the documented
 *   mkdir d; trexio_open(d, 'w', TREXIO_TEXT)
 * workflow still works. */

  const char plain_dir[] = TREXIO_FILE ".plain";
  char unrelated_path[512];
  char metadata_path[512];
  char lock_path[512];
  trexio_t* file = NULL;
  trexio_exit_code rc;
  int ret;

/*================= START OF TEST ==================*/

  // start clean: a run that aborted inside trexio_open leaves a .lock behind,
  // metadata.txt can only be there if some earlier run reached open+close
  (void) trexio_remove_directory_recursive(plain_dir);

  // a plain directory, unrelated to TREXIO
  ret = TEST_MKDIR(plain_dir);
  assert (ret == 0);

  // sub-paths of that directory (the buffer sizes are ours, not the library's)
  ret = snprintf(unrelated_path, sizeof(unrelated_path), "%s/unrelated.txt", plain_dir);
  assert (ret > 0 && ret < (int) sizeof(unrelated_path));
  ret = snprintf(metadata_path, sizeof(metadata_path), "%s/metadata.txt", plain_dir);
  assert (ret > 0 && ret < (int) sizeof(metadata_path));
  ret = snprintf(lock_path, sizeof(lock_path), "%s/.lock", plain_dir);
  assert (ret > 0 && ret < (int) sizeof(lock_path));

  // an innocent file inside, it must survive the whole test untouched
  FILE* f = fopen(unrelated_path, "w");
  assert (f != NULL);
  ret = fprintf(f, "not a TREXIO file\n");
  assert (ret > 0);
  ret = fclose(f);
  assert (ret == 0);

  // 'w' + AUTO on a directory without metadata.txt: nothing to auto-detect
  file = trexio_open(plain_dir, 'w', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

  // 'r' + AUTO: same reason, an unrelated directory is not a TREXIO file
  file = trexio_open(plain_dir, 'r', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

  // 'u' + AUTO: auto-detection still finds no TREXIO file to update
  file = trexio_open(plain_dir, 'u', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

  // the auto-detection predicate itself: the path exists, but no TREXIO data
  rc = trexio_inquire(plain_dir);
  assert (rc == TREXIO_FILE_ERROR);

  // a refused open wrote nothing: this is what makes it non-destructive
  assert (!test_path_exists(metadata_path));
  assert (!test_path_exists(lock_path));

  // ... and it removed nothing either
  assert (test_path_exists(unrelated_path));

  // explicit TEXT + 'r' on a directory without metadata.txt is refused too,
  // and must not leave the .lock it used to write in the directory
  file = trexio_open(plain_dir, 'r', TREXIO_TEXT, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);
  assert (!test_path_exists(lock_path));

  // the marker must be a REGULAR file: a directory that happens to be called
  // metadata.txt is not one, so it does not turn plain_dir into a TREXIO file
  ret = TEST_MKDIR(metadata_path);
  assert (ret == 0);

  rc = trexio_inquire(plain_dir);
  assert (rc == TREXIO_FILE_ERROR);

  file = trexio_open(plain_dir, 'w', TREXIO_AUTO, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_FILE_ERROR);

  // it is an empty directory, so the recursive removal is enough
  rc = trexio_remove_directory_recursive(metadata_path);
  assert (rc == TREXIO_SUCCESS);

  // explicit TEXT + 'w' still adopts an existing directory (unchanged by design)
  file = trexio_open(plain_dir, 'w', TREXIO_TEXT, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);

  // metadata.txt is written at close: the directory is a TREXIO file only now
  assert (test_path_exists(metadata_path));
  rc = trexio_inquire(plain_dir);
  assert (rc == TREXIO_SUCCESS);

  // adoption did not clobber the caller's own file
  assert (test_path_exists(unrelated_path));

  // clean up (the .lock left by the successful open goes with the directory)
  rc = trexio_remove_directory_recursive(plain_dir);
  assert (rc == TREXIO_SUCCESS);
  assert (!test_path_exists(plain_dir));

/*================= END OF TEST ==================*/

  return 0;
}


static int test_open_errors (const back_end_t backend) {

/* Try to call trexio_open with bad arguments */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open non-existing file in 'r' (read) mode, should return TREXIO_OPEN_ERROR
  file = trexio_open(TREXIO_VOID, 'r', backend, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_OPEN_ERROR);
  fprintf(stderr, "%s \n", trexio_string_of_error(rc));

  // open file with empty file name, should return TREXIO_INVALID_ARG_1
  file = trexio_open("", 'w', backend, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_INVALID_ARG_1);
  fprintf(stderr, "%s \n", trexio_string_of_error(rc));

  // open existing file in non-supported I/O mode, should return TREXIO_INVALID_ARG_2
  file = trexio_open(TREXIO_FILE, 'k', backend, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_INVALID_ARG_2);
  fprintf(stderr, "%s \n", trexio_string_of_error(rc));

  // open existing file with non-supported back end, should return TREXIO_INVALID_ARG_3
  file = trexio_open(TREXIO_FILE, 'w', 666, &rc);
  assert (file == NULL);
  assert (rc == TREXIO_INVALID_ARG_3);
  fprintf(stderr, "%s \n", trexio_string_of_error(rc));

  // check the getting a backend with a null file returns an error
  back_end_t local_backend;
  rc = trexio_get_back_end(NULL, &local_backend);
  assert (rc == TREXIO_INVALID_ARG_1);
/*================= END OF TEST ==================*/

  return 0;
}


static int test_inquire () {

/* Try to call trexio_inquire function */

  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // inquire non-existing file
  rc = trexio_inquire(TREXIO_VOID);
  assert (rc == TREXIO_FAILURE);

  // inquire existing file
  rc = trexio_inquire(TREXIO_FILE);
  assert (rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


int main(void) {

/*============== Test launcher ================*/

  int rc;
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_open_w     (TREXIO_FILE, TEST_BACKEND);
  test_open_r     (TREXIO_FILE, TEST_BACKEND);
  test_open_auto  (TREXIO_FILE);
  test_open_auto_errors();
  test_open_auto_plain_directory();
  test_open_errors(TEST_BACKEND);
  test_inquire    ();

  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  return 0;
}
