/* modules/movie/sdk/mpv_err.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_err.c"

#include "src/smoke/smoke.h"

TEST(MPVERR_Init_runs)
{
    smoke_boot();
    MPVERR_Init();
    smoke_frames(60);
}

TEST(MPVERR_InitErrInf_runs)
{
    smoke_boot();
    MPVERR_InitErrInf((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_SetErrFunc_runs)
{
    smoke_boot();
    MPV_SetErrFunc((void *)&smoke_zeros, (void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_GetErrInf_runs)
{
    smoke_boot();
    MPV_GetErrInf((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVERR_SetCode_runs)
{
    smoke_boot();
    MPVERR_SetCode((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
