/* modules/movie/sdk/mpv_bdec.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_bdec.c"

#include "src/smoke/smoke.h"

TEST(MPVBDEC_Init_runs)
{
    smoke_boot();
    MPVBDEC_Init((void *)&smoke_zeros);
    smoke_frames(60);
}
