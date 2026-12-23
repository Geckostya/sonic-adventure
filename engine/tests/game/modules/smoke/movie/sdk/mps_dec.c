/* modules/movie/sdk/mps_dec.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mpsdec_DecPackHd, mpsdec_DecSysHd, mpsdec_DecPketHd */
#include "check.h"

#include "movie/sdk/mps_dec.c"

#include "src/smoke/smoke.h"

TEST(MPSDEC_Init_runs)
{
    smoke_boot();
    MPSDEC_Init();
    smoke_frames(60);
}

TEST(MPSDEC_Finish_runs)
{
    smoke_boot();
    MPSDEC_Finish();
    smoke_frames(60);
}

TEST(MPS_DecHd_runs)
{
    smoke_boot();
    MPS_DecHd((void *)&smoke_zeros, (void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpsdec_DecOneHd_runs)
{
    smoke_boot();
    mpsdec_DecOneHd((void *)&smoke_zeros, (void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
