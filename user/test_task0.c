#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

// LCG formula: x_{n+1} = 1664525 * x_n + 1013904223  (mod 2^32)

int
main(void)
{
  printf("=== Task 0: PRNG (LCG) Tests ===\n\n");

  // --- Test 1: known first value from seed=1 ---
  // x1 = 1664525*1 + 1013904223 = 1015568748
  lcg_srand(1);
  uint r = lcg_rand();
  printf("[1] seed=1  first rand = %d  (expected 1015568748) -> %s\n",
         (int)r, r == 1015568748 ? "PASS" : "FAIL");

  // --- Test 2: known first value from seed=0 ---
  // x1 = 1664525*0 + 1013904223 = 1013904223
  lcg_srand(0);
  r = lcg_rand();
  printf("[2] seed=0  first rand = %d  (expected 1013904223) -> %s\n",
         (int)r, r == 1013904223 ? "PASS" : "FAIL");

  // --- Test 3: reseeding produces identical sequence ---
  lcg_srand(42);
  uint a1 = lcg_rand(), a2 = lcg_rand(), a3 = lcg_rand();
  lcg_srand(42);
  uint b1 = lcg_rand(), b2 = lcg_rand(), b3 = lcg_rand();
  int ok = (a1 == b1 && a2 == b2 && a3 == b3);
  printf("[3] reseed determinism -> %s\n", ok ? "PASS" : "FAIL");
  printf("    sequence(seed=42): %x  %x  %x\n", a1, a2, a3);

  // --- Test 4: consecutive calls advance the state ---
  lcg_srand(1);
  uint v1 = lcg_rand();
  uint v2 = lcg_rand();
  printf("[4] two consecutive calls differ -> %s\n",
         v1 != v2 ? "PASS" : "FAIL");

  // --- Test 5: modulo useful for group assignment ---
  printf("[5] ten group draws (seed=7, %%4): ");
  lcg_srand(7);
  for (int i = 0; i < 10; i++)
    printf("%d ", lcg_rand() % 4);
  printf("\n");

  printf("\n=== Task 0 tests done ===\n");
  exit(0);
}
