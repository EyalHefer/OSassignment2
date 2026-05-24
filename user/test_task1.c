#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

#define NPROC   10
#define GROUPS   3

// --- setgid / getgid ---
void
test_gid(void)
{
  printf("--- setgid / getgid ---\n");

  // default gid is 0 (zero-initialised in kernel)
  int g = getgid();
  printf("default gid = %d (expected 0) -> %s\n", g, g == 0 ? "PASS" : "FAIL");

  setgid(5);
  g = getgid();
  printf("after setgid(5): gid = %d (expected 5) -> %s\n", g, g == 5 ? "PASS" : "FAIL");

  setgid(0);  // restore
}

// --- single-process create / acquire / release / destroy ---
void
test_basic_lock(void)
{
  printf("--- basic lock (single process) ---\n");

  int lid = israeli_create(50);
  printf("israeli_create(50) = %d (expected >=0) -> %s\n",
         lid, lid >= 0 ? "PASS" : "FAIL");

  int r = israeli_acquire(lid);
  printf("israeli_acquire    = %d (expected  0) -> %s\n",
         r, r == 0 ? "PASS" : "FAIL");

  r = israeli_release(lid);
  printf("israeli_release    = %d (expected  0) -> %s\n",
         r, r == 0 ? "PASS" : "FAIL");

  r = israeli_destroy(lid);
  printf("israeli_destroy    = %d (expected  0) -> %s\n",
         r, r == 0 ? "PASS" : "FAIL");

  // invalid id should return -1
  r = israeli_acquire(-1);
  printf("israeli_acquire(-1)= %d (expected -1) -> %s\n",
         r, r == -1 ? "PASS" : "FAIL");

  // destroyed lock should return -1
  r = israeli_destroy(lid);
  printf("re-destroy         = %d (expected -1) -> %s\n",
         r, r == -1 ? "PASS" : "FAIL");
}

// --- multi-process contention with a given favoritism coefficient ---
void
test_contention(int favoritism)
{
  printf("--- %d processes, %d groups, favoritism=%d%% ---\n",
         NPROC, GROUPS, favoritism);

  int lid = israeli_create(favoritism);
  lcg_srand(getpid());

  for (int i = 0; i < NPROC; i++) {
    if (fork() == 0) {
      setgid(lcg_rand() % GROUPS);
      israeli_acquire(lid);
      printf("  pid=%d gid=%d acquired\n", getpid(), getgid());
      sleep(3);
      israeli_release(lid);
      exit(0);
    }
  }

  for (int i = 0; i < NPROC; i++)
    wait(0);

  israeli_destroy(lid);
  printf("  all done.\n");
}

int
main(void)
{
  printf("=== Task 1: Israeli Lock Tests ===\n\n");

  test_gid();
  printf("\n");

  test_basic_lock();
  printf("\n");

  test_contention(0);    // pure FIFO — no favoritism
  printf("\n");

  test_contention(100);  // maximum favoritism — same-gid preferred always
  printf("\n");

  printf("=== Task 1 tests done ===\n");
  exit(0);
}
