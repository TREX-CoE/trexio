#include "trexio.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

static int test_pre_close_1 (const char* file_name, const back_end_t backend)
{
/* Check if nelec = nup + ndn */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'write' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  // write parameters
  int32_t nup = 4;
  int32_t ndn = 3;
  int32_t nelec = 0;

  rc = trexio_write_electron_up_num(file, nup);
  assert (rc == TREXIO_SUCCESS);

  rc = trexio_write_electron_dn_num(file, ndn);
  assert (rc == TREXIO_SUCCESS);

  // close file
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);


  // re-open file
  file = trexio_open(file_name, 'r', backend, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  rc = trexio_read_electron_num(file, &nelec);
  assert (rc == TREXIO_SUCCESS);
  printf("nup  : %d\n", nup);
  printf("ndn  : %d\n", ndn);
  printf("nelec: %d\n", nelec);
  assert (nelec == nup + ndn);

  // close file
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}

static int test_pre_close_2 (const char* file_name, const back_end_t backend)
{
/* Check if nelec = nup */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'write' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  // write parameters
  int32_t nup = 4;
  int32_t nelec = 0;

  rc = trexio_write_electron_up_num(file, nup);
  assert (rc == TREXIO_SUCCESS);

  // close file
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);


  // re-open file
  file = trexio_open(file_name, 'r', backend, &rc);
  assert (file != NULL);
  assert (rc == TREXIO_SUCCESS);

  rc = trexio_read_electron_num(file, &nelec);
  assert (rc == TREXIO_SUCCESS);
  assert (nelec == nup);

  // close file
  rc = trexio_close(file);
  assert (rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_pre_close_3 (const char* file_name, const back_end_t backend)
{
/* Test that writing both ao.cartesian and ao.cartesian_shell fails with TREXIO_AMBIGUOUS_CARTESIAN */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'w' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  // Minimal basis setup required to write ao.cartesian_shell (needs basis.shell_num)
  int32_t shell_num = 2;
  rc = trexio_write_basis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  // ao.num is typically the dimensioning attribute — write it so the ao group is valid
  int32_t ao_num = 6;
  rc = trexio_write_ao_num(file, ao_num);
  assert(rc == TREXIO_SUCCESS);

  // Write ao.cartesian (sets all shells to cartesian)
  int32_t cartesian_value = 1;
  rc = trexio_write_ao_cartesian(file, cartesian_value);
  assert(rc == TREXIO_SUCCESS);

  // Write ao.cartesian_shell per shell (flags {0, 1}): having both ao.cartesian
  // and ao.cartesian_shell is invalid
  int32_t shell_flags[2] = {0, 1};
  rc = trexio_write_ao_cartesian_shell(file, shell_flags);
  assert(rc == TREXIO_SUCCESS);

  // Close file — should fail with TREXIO_AMBIGUOUS_CARTESIAN
  rc = trexio_close(file);
  assert(rc == TREXIO_AMBIGUOUS_CARTESIAN);
  printf("Correctly detected ambiguous cartesian/cartesian_shell at close.\n");

/*--- The file stays inconsistent on disk: a reader closing it gets the same
      code, where it means the file is invalid rather than that a read
      failed ---*/

  file = trexio_open(file_name, 'r', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);
  assert(trexio_has_ao_cartesian(file) == TREXIO_SUCCESS);
  assert(trexio_has_ao_cartesian_shell(file) == TREXIO_SUCCESS);
  rc = trexio_close(file);
  assert(rc == TREXIO_AMBIGUOUS_CARTESIAN);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_cartesian_valid_writes (const char* file_name, const back_end_t backend)
{
/* Test that writing exactly one of ao.cartesian or ao.cartesian_shell succeeds */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*--- Only ao.cartesian (should succeed) ---*/

  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  int32_t shell_num = 2;
  rc = trexio_write_basis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t ao_num = 6;
  rc = trexio_write_ao_num(file, ao_num);
  assert(rc == TREXIO_SUCCESS);

  // Write only ao.cartesian (no cartesian_shell)
  int32_t cartesian_value = 0;
  rc = trexio_write_ao_cartesian(file, cartesian_value);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*--- Reopen and verify ---*/

  file = trexio_open(file_name, 'r', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  trexio_exit_code cartesian_exists = trexio_has_ao_cartesian(file);
  assert(cartesian_exists == TREXIO_SUCCESS);

  int read_val = -1;
  rc = trexio_read_ao_cartesian(file, &read_val);
  assert(rc == TREXIO_SUCCESS);
  assert(read_val == 0);

  trexio_exit_code shell_exists = trexio_has_ao_cartesian_shell(file);
  assert(shell_exists == TREXIO_HAS_NOT); // should NOT have cartesian_shell

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*--- Now test with a fresh file using ao.cartesian_shell (should also succeed) ---*/

  rc = RM_COMMAND_RESULT;
  assert(rc == 0);

  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  shell_num = 2;
  rc = trexio_write_basis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  ao_num = 6;
  rc = trexio_write_ao_num(file, ao_num);
  assert(rc == TREXIO_SUCCESS);

  // Write only ao.cartesian_shell (no cartesian)
  int32_t shell_flags[2] = {0, 1};
  rc = trexio_write_ao_cartesian_shell(file, shell_flags);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*--- Reopen and verify ---*/

  file = trexio_open(file_name, 'r', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  trexio_exit_code shell_exists2 = trexio_has_ao_cartesian_shell(file);
  assert(shell_exists2 == TREXIO_SUCCESS);

  int32_t shell_read[2];
  rc = trexio_read_ao_cartesian_shell(file, shell_read);
  assert(rc == TREXIO_SUCCESS);
  assert(shell_read[0] == 0);
  assert(shell_read[1] == 1);

  trexio_exit_code cartesian_exists2 = trexio_has_ao_cartesian(file);
  assert(cartesian_exists2 == TREXIO_HAS_NOT);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_cartesian_across_groups (const char* file_name, const back_end_t backend)
{
/* Test that ao.cartesian and auxao.cartesian_shell, in different groups, are
   accepted together */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'w' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  int32_t shell_num = 2;
  rc = trexio_write_basis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t ao_num = 6;
  rc = trexio_write_ao_num(file, ao_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t aux_shell_num = 2;
  rc = trexio_write_auxbasis_shell_num(file, aux_shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t auxao_num = 6;
  rc = trexio_write_auxao_num(file, auxao_num);
  assert(rc == TREXIO_SUCCESS);

  // One group states its character for all shells, the other shell by shell:
  // the exclusion is per group, so the two statements do not conflict
  int32_t cartesian_value = 1;
  rc = trexio_write_ao_cartesian(file, cartesian_value);
  assert(rc == TREXIO_SUCCESS);

  int32_t aux_shell_flags[2] = {0, 1};
  rc = trexio_write_auxao_cartesian_shell(file, aux_shell_flags);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*--- Reopen and verify that both statements were kept ---*/

  file = trexio_open(file_name, 'r', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  assert(trexio_has_ao_cartesian(file) == TREXIO_SUCCESS);
  assert(trexio_has_auxao_cartesian_shell(file) == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_cartesian_missing (const char* file_name, const back_end_t backend)
{
/* Test that an ao group that states neither ao.cartesian nor ao.cartesian_shell
   fails with TREXIO_MISSING_CARTESIAN, for a writer and for a reader */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'w' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  // basis.shell_num and ao.num make the ao group present, without any
  // cartesian/spherical information
  int32_t shell_num = 2;
  rc = trexio_write_basis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t ao_num = 6;
  rc = trexio_write_ao_num(file, ao_num);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_MISSING_CARTESIAN);

/*--- Reopen read-only: the file is invalid, and says so at close ---*/

  file = trexio_open(file_name, 'r', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  assert(trexio_has_ao_cartesian(file) == TREXIO_HAS_NOT);
  assert(trexio_has_ao_cartesian_shell(file) == TREXIO_HAS_NOT);

  rc = trexio_close(file);
  assert(rc == TREXIO_MISSING_CARTESIAN);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_cartesian_missing_auxao (const char* file_name, const back_end_t backend)
{
/* Test that an auxao group with neither flag fails with TREXIO_MISSING_CARTESIAN */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  int32_t auxbasis_shell_num = 2;
  rc = trexio_write_auxbasis_shell_num(file, auxbasis_shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t auxao_num = 6;
  rc = trexio_write_auxao_num(file, auxao_num);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_MISSING_CARTESIAN);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_cartesian_missing_auxao2 (const char* file_name, const back_end_t backend)
{
/* Test that an auxao2 group with neither flag fails with TREXIO_MISSING_CARTESIAN */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  int32_t auxbasis2_shell_num = 2;
  rc = trexio_write_auxbasis2_shell_num(file, auxbasis2_shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t auxao2_num = 6;
  rc = trexio_write_auxao2_num(file, auxao2_num);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_MISSING_CARTESIAN);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_no_basis (const char* file_name, const back_end_t backend)
{
/* Test that a file holding only a geometry has no basis group, and closes */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  int32_t nucleus_num = 2;
  rc = trexio_write_nucleus_num(file, nucleus_num);
  assert(rc == TREXIO_SUCCESS);

  double coord[6] = {0., 0., 0., 0., 0., 1.4};
  rc = trexio_write_nucleus_coord(file, coord);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


static int test_pre_close_auxao_ambiguous (const char* file_name, const back_end_t backend)
{
/* Test that writing both auxao.cartesian and auxao.cartesian_shell fails with TREXIO_AMBIGUOUS_CARTESIAN */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'w' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  // Minimal basis setup required to write auxao.cartesian_shell (needs auxbasis.shell_num)
  int32_t shell_num = 2;
  rc = trexio_write_auxbasis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  // auxao.num is the dimensioning attribute of the auxao group
  int32_t auxao_num = 6;
  rc = trexio_write_auxao_num(file, auxao_num);
  assert(rc == TREXIO_SUCCESS);

  // Write auxao.cartesian (sets all auxiliary shells to cartesian)
  int32_t cartesian_value = 1;
  rc = trexio_write_auxao_cartesian(file, cartesian_value);
  assert(rc == TREXIO_SUCCESS);

  // Write auxao.cartesian_shell per shell: having both flags is invalid
  int32_t shell_flags[2] = {0, 1};
  rc = trexio_write_auxao_cartesian_shell(file, shell_flags);
  assert(rc == TREXIO_SUCCESS);

  // Close file — should fail with TREXIO_AMBIGUOUS_CARTESIAN
  rc = trexio_close(file);
  assert(rc == TREXIO_AMBIGUOUS_CARTESIAN);
  printf("Correctly detected ambiguous auxao cartesian/cartesian_shell at close.\n");

/*================= END OF TEST ==================*/

  return 0;
}


static int test_pre_close_auxao2_ambiguous (const char* file_name, const back_end_t backend)
{
/* Test that writing both auxao2.cartesian and auxao2.cartesian_shell fails with TREXIO_AMBIGUOUS_CARTESIAN */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'w' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  // Minimal basis setup required to write auxao2.cartesian_shell (needs auxbasis2.shell_num)
  int32_t shell_num = 2;
  rc = trexio_write_auxbasis2_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  // auxao2.num is the dimensioning attribute of the auxao2 group
  int32_t auxao2_num = 6;
  rc = trexio_write_auxao2_num(file, auxao2_num);
  assert(rc == TREXIO_SUCCESS);

  // Write auxao2.cartesian (sets all auxiliary shells to cartesian)
  int32_t cartesian_value = 1;
  rc = trexio_write_auxao2_cartesian(file, cartesian_value);
  assert(rc == TREXIO_SUCCESS);

  // Write auxao2.cartesian_shell per shell: having both flags is invalid
  int32_t shell_flags[2] = {0, 1};
  rc = trexio_write_auxao2_cartesian_shell(file, shell_flags);
  assert(rc == TREXIO_SUCCESS);

  // Close file — should fail with TREXIO_AMBIGUOUS_CARTESIAN
  rc = trexio_close(file);
  assert(rc == TREXIO_AMBIGUOUS_CARTESIAN);
  printf("Correctly detected ambiguous auxao2 cartesian/cartesian_shell at close.\n");

/*================= END OF TEST ==================*/

  return 0;
}


static int test_pre_close_auxao_valid (const char* file_name, const back_end_t backend)
{
/* Test that writing only auxao.cartesian_shell succeeds */

  trexio_t* file = NULL;
  trexio_exit_code rc;

/*================= START OF TEST ==================*/

  // open file in 'w' mode
  file = trexio_open(file_name, 'w', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  int32_t shell_num = 2;
  rc = trexio_write_auxbasis_shell_num(file, shell_num);
  assert(rc == TREXIO_SUCCESS);

  int32_t auxao_num = 6;
  rc = trexio_write_auxao_num(file, auxao_num);
  assert(rc == TREXIO_SUCCESS);

  // Write only auxao.cartesian_shell (no auxao.cartesian)
  int32_t shell_flags[2] = {0, 1};
  rc = trexio_write_auxao_cartesian_shell(file, shell_flags);
  assert(rc == TREXIO_SUCCESS);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*--- Reopen and verify ---*/

  file = trexio_open(file_name, 'r', backend, &rc);
  assert(file != NULL);
  assert(rc == TREXIO_SUCCESS);

  trexio_exit_code shell_exists = trexio_has_auxao_cartesian_shell(file);
  assert(shell_exists == TREXIO_SUCCESS);

  int32_t shell_read[2];
  rc = trexio_read_auxao_cartesian_shell(file, shell_read);
  assert(rc == TREXIO_SUCCESS);
  assert(shell_read[0] == 0);
  assert(shell_read[1] == 1);

  trexio_exit_code cartesian_exists = trexio_has_auxao_cartesian(file);
  assert(cartesian_exists == TREXIO_HAS_NOT);

  rc = trexio_close(file);
  assert(rc == TREXIO_SUCCESS);

/*================= END OF TEST ==================*/

  return 0;
}


int main()
{
/*============== Test launcher ================*/

  int rc;

  /* Each test opens TREXIO_FILE in 'w' mode, and a text-backend file is a
     directory that only loses the groups it rewrites, so a path left over
     from an earlier test -- or from an aborted run -- can carry an attribute
     into the next one. Every step therefore starts from a clean path. */

  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_pre_close_1 (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_pre_close_2 (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_pre_close_3 (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_cartesian_valid_writes (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_pre_close_auxao_ambiguous (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_pre_close_auxao2_ambiguous (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_pre_close_auxao_valid (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_cartesian_across_groups (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_cartesian_missing (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_cartesian_missing_auxao (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_cartesian_missing_auxao2 (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  test_no_basis (TREXIO_FILE, TEST_BACKEND);
  rc = RM_COMMAND_RESULT;
  assert (rc == 0);

  return 0;
}
