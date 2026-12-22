/* modules/movie/sdk/dct_fz.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/dct_fz.c"

#include "src/smoke/smoke.h"

TEST(DCT_FzInit_runs)
{
    smoke_boot();
    DCT_FzInit((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(DCT_FzInitPa_runs)
{
    smoke_boot();
    DCT_FzInitPa((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(DCT_FzTrans6Blk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    DCT_FzTrans6Blk((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(DCT_FzTransCbp_runs)
{
    smoke_boot();
    DCT_FzTransCbp((void *)&smoke_zeros);
    smoke_frames(60);
}
