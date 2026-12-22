/* modules/movie/sdk/mpv_deli.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_deli.c"

#include "src/smoke/smoke.h"

TEST(MPV_CheckDelim_runs)
{
    smoke_boot();
    MPV_CheckDelim((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_BsearchDelim_runs)
{
    smoke_boot();
    MPV_BsearchDelim((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(MPV_SearchDelim_runs)
{
    smoke_boot();
    MPV_SearchDelim((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(MPV_CopyStm_runs)
{
    smoke_boot();
    MPV_CopyStm((void *)&smoke_zeros, (void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}
