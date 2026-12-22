/* modules/movie/sdk/mpv_cdec.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_cdec.c"

#include "src/smoke/smoke.h"

TEST(MPVCDEC_IntraBlocks_runs)
{
    smoke_boot();
    MPVCDEC_IntraBlocks((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCDEC_NintraBlocks_runs)
{
    smoke_boot();
    MPVCDEC_NintraBlocks((void *)&smoke_zeros);
    smoke_frames(60);
}
