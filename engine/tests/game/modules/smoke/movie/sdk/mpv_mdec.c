/* modules/movie/sdk/mpv_mdec.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_mdec.c"

#include "src/smoke/smoke.h"

TEST(MPVMDEC_IntraBlocks_runs)
{
    smoke_boot();
    MPVMDEC_IntraBlocks((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVMDEC_NintraBlocks_runs)
{
    smoke_boot();
    MPVMDEC_NintraBlocks((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvmdec_AwayIntraYblock_runs)
{
    smoke_boot();
    mpvmdec_AwayIntraYblock();
    smoke_frames(60);
}

TEST(mpvmdec_AwayIntraCblock_runs)
{
    smoke_boot();
    mpvmdec_AwayIntraCblock();
    smoke_frames(60);
}

TEST(mpvmdec_AwayNintraBlock_runs)
{
    smoke_boot();
    mpvmdec_AwayNintraBlock();
    smoke_frames(60);
}
