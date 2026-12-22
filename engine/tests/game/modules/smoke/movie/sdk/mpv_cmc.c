/* modules/movie/sdk/mpv_cmc.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_cmc.c"

#include "src/smoke/smoke.h"

TEST(MPVCMC_Init_runs)
{
    smoke_boot();
    MPVCMC_Init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_InitObj_runs)
{
    smoke_boot();
    MPVCMC_InitObj((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_InitMcOiRt_runs)
{
    smoke_boot();
    MPVCMC_InitMcOiRt((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_IntraRt_runs)
{
    smoke_boot();
    MPVCMC_IntraRt((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_IntraTa_runs)
{
    smoke_boot();
    MPVCMC_IntraTa((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_ForwardRt_runs)
{
    smoke_boot();
    MPVCMC_ForwardRt((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_ForwardTa_runs)
{
    smoke_boot();
    MPVCMC_ForwardTa((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_Backward_runs)
{
    smoke_boot();
    MPVCMC_Backward((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_BiDirect_runs)
{
    smoke_boot();
    MPVCMC_BiDirect((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVCMC_PpicSkipped_runs)
{
    smoke_boot();
    MPVCMC_PpicSkipped((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(MPVCMC_BpicSkipped_runs)
{
    smoke_boot();
    MPVCMC_BpicSkipped((void *)&smoke_zeros, 1);
    smoke_frames(60);
}
