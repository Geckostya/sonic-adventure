/* modules/movie/sdk/memcpyb.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/memcpyb.c"

#include "src/smoke/smoke.h"

TEST(UTY_MemcpyByte_runs)
{
    smoke_boot();
    UTY_MemcpyByte((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
