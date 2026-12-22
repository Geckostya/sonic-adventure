/* modules/movie/sdk/mps_get.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mps_get.c"

#include "src/smoke/smoke.h"

TEST(MPSGET_Init_runs)
{
    smoke_boot();
    MPSGET_Init();
    smoke_frames(60);
}

TEST(MPSGET_Finish_runs)
{
    smoke_boot();
    MPSGET_Finish();
    smoke_frames(60);
}

TEST(MPS_GetPackHd_runs)
{
    smoke_boot();
    MPS_GetPackHd((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPS_GetSysHd_runs)
{
    smoke_boot();
    MPS_GetSysHd((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(MPS_GetPketHd_runs)
{
    smoke_boot();
    MPS_GetPketHd((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
