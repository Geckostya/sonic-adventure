/* modules/movie/sdk/mpv_frm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_frm.c"

#include "src/smoke/smoke.h"

TEST(MPV_DecodeFrm_runs)
{
    fault_zeros = 1;
    smoke_boot();
    MPV_DecodeFrm((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_SkipFrm_runs)
{
    smoke_boot();
    MPV_SkipFrm((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVFRM_Init_runs)
{
    smoke_boot();
    MPVFRM_Init();
    smoke_frames(60);
}
