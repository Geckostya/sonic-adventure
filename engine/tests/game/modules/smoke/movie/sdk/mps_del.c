/* modules/movie/sdk/mps_del.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mps_del.c"

#include "src/smoke/smoke.h"

TEST(MPSDEL_CheckDelim_runs)
{
    smoke_boot();
    MPSDEL_CheckDelim((void *)&smoke_zeros);
    smoke_frames(60);
}
