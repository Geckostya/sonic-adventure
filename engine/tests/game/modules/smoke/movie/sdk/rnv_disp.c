/* modules/movie/sdk/rnv_disp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwRnvDisp, mwRnvDraw */
#include "check.h"

#include "movie/sdk/rnv_disp.c"

#include "src/smoke/smoke.h"

TEST(mwRnvSetVertexBuffer_runs)
{
    smoke_boot();
    mwRnvSetVertexBuffer((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvInitVertexContextOpaq_runs)
{
    smoke_boot();
    mwRnvInitVertexContextOpaq((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvInitDisp_runs)
{
    smoke_boot();
    mwRnvInitDisp();
    smoke_frames(60);
}

TEST(mwRnvSetBilinearFilterSw_runs)
{
    smoke_boot();
    mwRnvSetBilinearFilterSw(0);
    smoke_frames(60);
}

TEST(mwRnvGetBilinearFilterSw_runs)
{
    smoke_boot();
    mwRnvGetBilinearFilterSw();
    smoke_frames(60);
}

TEST(mwRnvCalcDef_runs)
{
    smoke_boot();
    mwRnvCalcDef((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwRnvSetDispPos_runs)
{
    smoke_boot();
    mwRnvSetDispPos((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(mwRnvSetDispSize_runs)
{
    smoke_boot();
    mwRnvSetDispSize((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(mwRnvCalcVtex_runs)
{
    smoke_boot();
    mwRnvCalcVtex((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvSetBright_runs)
{
    smoke_boot();
    mwRnvSetBright((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwRnvSetBrightOfst_runs)
{
    smoke_boot();
    mwRnvSetBrightOfst((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwRnvGetBright_runs)
{
    smoke_boot();
    mwRnvGetBright((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvGetBrightOfst_runs)
{
    smoke_boot();
    mwRnvGetBrightOfst((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvDispMovieTexture_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwRnvDispMovieTexture((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvDispMbTexture_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwRnvDispMbTexture((void *)&smoke_zeros, 0, 0, 1.0F, 1.0F, 0, 0);
    smoke_frames(60);
}

TEST(mwRnvCheckSj_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwRnvCheckSj((void *)&smoke_zeros);
    smoke_frames(60);
}
