/* modules/movie/sdk/mpv_vlc.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_vlc.c"

#include "src/smoke/smoke.h"

TEST(MPVVLC_IsVlcSizErr_runs)
{
    smoke_boot();
    MPVVLC_IsVlcSizErr();
    smoke_frames(60);
}

TEST(MPVVLC_Init_runs)
{
    smoke_boot();
    MPVVLC_Init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvvlc_InitMbai_runs)
{
    smoke_boot();
    mpvvlc_InitMbai();
    smoke_frames(60);
}

TEST(mpvvlc_InitMbType_runs)
{
    smoke_boot();
    mpvvlc_InitMbType();
    smoke_frames(60);
}

TEST(mpvvlc_InitDcSiz_runs)
{
    smoke_boot();
    mpvvlc_InitDcSiz();
    smoke_frames(60);
}

TEST(mpvvlc_InitRunLevel_runs)
{
    smoke_boot();
    mpvvlc_InitRunLevel();
    smoke_frames(60);
}
