/* modules/movie/sdk/mpvadec.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpvadec.c"

#include "src/smoke/smoke.h"

TEST(MPV_DecodePicAtr_runs)
{
    smoke_boot();
    MPV_DecodePicAtr((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecShc_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mpvdec_DecShc((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_InitIqm_runs)
{
    smoke_boot();
    mpvdec_InitIqm((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_InitNqm_runs)
{
    smoke_boot();
    mpvdec_InitNqm((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_InitMbAdr2Pos_runs)
{
    smoke_boot();
    mpvdec_InitMbAdr2Pos((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecGsc_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mpvdec_DecGsc((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecPsc_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mpvdec_DecPsc((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_GoNextLayer_runs)
{
    smoke_boot();
    mpvdec_GoNextLayer((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mpvdec_GoNextDelim_runs)
{
    smoke_boot();
    mpvdec_GoNextDelim((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_GetPicAtr_runs)
{
    smoke_boot();
    MPV_GetPicAtr((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPV_GetBitRate_runs)
{
    smoke_boot();
    MPV_GetBitRate((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVDEC_DecPicture_runs)
{
    smoke_boot();
    MPVDEC_DecPicture((void *)&smoke_zeros, (void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_Recover_runs)
{
    smoke_boot();
    mpvdec_Recover((void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecSlice_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mpvdec_DecSlice((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecIpicMb_runs)
{
    smoke_boot();
    mpvdec_DecIpicMb((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecPpicMb_runs)
{
    smoke_boot();
    mpvdec_DecPpicMb((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_ResetMv_runs)
{
    smoke_boot();
    mpvdec_ResetMv((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_ResetDc_runs)
{
    smoke_boot();
    mpvdec_ResetDc((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_MotionSub_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mpvdec_MotionSub((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecBpicMb_runs)
{
    smoke_boot();
    mpvdec_DecBpicMb((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_DecDpicMb_runs)
{
    smoke_boot();
    mpvdec_DecDpicMb((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpvdec_WaitCnt_runs)
{
    smoke_boot();
    mpvdec_WaitCnt(1);
    smoke_frames(60);
}
