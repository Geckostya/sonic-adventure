/* modules/movie/sdk/mpv_mc.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_mc.c"

#include "src/smoke/smoke.h"

TEST(MPVMC_Init_runs)
{
    smoke_boot();
    MPVMC_Init((void *)&smoke_zeros);
    smoke_frames(60);
}
