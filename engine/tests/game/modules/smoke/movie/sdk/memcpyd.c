/* modules/movie/sdk/memcpyd.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/memcpyd.c"

#include "src/smoke/smoke.h"

TEST(UTY_MemcpyDword_runs)
{
    smoke_boot();
    UTY_MemcpyDword((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
