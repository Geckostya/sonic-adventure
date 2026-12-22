/* Force-included (-include) into each test that compiles the game's C off
 * Windows. The game reads rand() as 15 bits, as the console's and Windows'
 * C libraries give it, and scales it by RAND_SCALE, 1 / (RAND_MAX + 1). glibc's
 * RAND_MAX is 2^31 - 1, so RAND_MAX + 1 overflows to a negative scale and a
 * loop that picks at random until it lands near enough never ends. So
 * RAND_MAX is Windows' 0x7fff here, and fakes/rand.c gives Windows' rand,
 * that a test's expectations read the same random numbers on each host */
#ifndef GAME_TEST_RAND_H
#define GAME_TEST_RAND_H
#include <stdlib.h>
#undef RAND_MAX
#define RAND_MAX 0x7fff
#endif
