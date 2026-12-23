/* Windows' C library's rand, for the tests off Windows: see rand.h. The seed
 * is srand.c's, so a test that defines rand, as some do, still links with the
 * srand a game source calls */
#ifndef _WIN32
#include <stdlib.h>

extern unsigned int fake_rand_seed;

int rand(void)
{
    fake_rand_seed = fake_rand_seed * 214013U + 2531011U;
    return (int)(fake_rand_seed >> 16 & 0x7fff);
}
#endif
