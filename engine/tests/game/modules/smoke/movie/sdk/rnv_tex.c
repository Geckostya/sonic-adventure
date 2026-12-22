/* modules/movie/sdk/rnv_tex.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwRnvLoadTexture */
#include "check.h"

#include "movie/sdk/rnv_tex.c"

#include "src/smoke/smoke.h"

TEST(mwlrnv_km_error_check_runs)
{
    smoke_boot();
    mwlrnv_km_error_check(0);
    smoke_frames(60);
}

TEST(mwlrnv_calc_texsize_runs)
{
    smoke_boot();
    mwlrnv_calc_texsize(0, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvAllocTex_runs)
{
    smoke_boot();
    mwRnvAllocTex((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(mwRnvFreeTex_runs)
{
    smoke_boot();
    mwRnvFreeTex((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvGetNumRoomTex_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwRnvGetNumRoomTex((void *)&smoke_zeros);
    smoke_frames(60);
}
