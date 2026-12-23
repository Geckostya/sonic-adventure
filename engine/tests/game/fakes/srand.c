/* Windows' C library's srand, with rand.c's seed */
#ifndef _WIN32
#include <stdlib.h>

unsigned int fake_rand_seed = 1;

void srand(unsigned int seed)
{
    fake_rand_seed = seed;
}
#endif
