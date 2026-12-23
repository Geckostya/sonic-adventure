/* modules/movie/sdk/mpv_mmc.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mpv_mmc.c"

#include "src/smoke/smoke.h"

TEST(MPVMMC_Intra_runs)
{
    smoke_boot();
    MPVMMC_Intra((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVMMC_Forward_runs)
{
    smoke_boot();
    MPVMMC_Forward((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVMMC_Backward_runs)
{
    smoke_boot();
    MPVMMC_Backward((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVMMC_BiDirect_runs)
{
    smoke_boot();
    MPVMMC_BiDirect((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPVMMC_PpicSkipped_runs)
{
    smoke_boot();
    MPVMMC_PpicSkipped((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(MPVMMC_BpicSkipped_runs)
{
    smoke_boot();
    MPVMMC_BpicSkipped((void *)&smoke_zeros, 1);
    smoke_frames(60);
}
