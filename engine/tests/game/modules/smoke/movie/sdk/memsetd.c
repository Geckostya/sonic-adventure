/* modules/movie/sdk/memsetd.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/memsetd.c"

#include "src/smoke/smoke.h"

TEST(UTY_MemsetDword_runs)
{
    smoke_boot();
    UTY_MemsetDword((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}
