/* modules/movie/sdk/mpv_lib.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_lib.c"

#include "src/smoke/smoke.h"

TEST(MPV_Init_runs)
{
    smoke_boot();
    MPV_Init(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVLIB_ConvIix_runs)
{
    smoke_boot();
    MPVLIB_ConvIix(0);
    smoke_frames(60);
}

TEST(MPVLIB_ConvOix_runs)
{
    smoke_boot();
    MPVLIB_ConvOix(0);
    smoke_frames(60);
}

TEST(mpvlib_InitUseLib_runs)
{
    smoke_boot();
    mpvlib_InitUseLib((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_Finish_runs)
{
    smoke_boot();
    MPV_Finish();
    smoke_frames(60);
}

TEST(MPV_Create_runs)
{
    smoke_boot();
    MPV_Create();
    smoke_frames(60);
}

TEST(MPV_GetDctCnt_runs)
{
    smoke_boot();
    MPV_GetDctCnt((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_Destroy_runs)
{
    smoke_boot();
    MPV_Destroy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_SetCond_runs)
{
    smoke_boot();
    MPV_SetCond((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(MPVLIB_CheckHn_runs)
{
    smoke_boot();
    MPVLIB_CheckHn((void *)&smoke_zeros);
    smoke_frames(60);
}
