/* modules/movie/sdk/sfd_mpv.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_mpv.c"

#include "src/smoke/smoke.h"

TEST(SFD_SetMpvPara_runs)
{
    smoke_boot();
    SFD_SetMpvPara((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFMPV_Init_runs)
{
    smoke_boot();
    SFMPV_Init((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Finish_runs)
{
    smoke_boot();
    SFMPV_Finish((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_ExecServer_runs)
{
    smoke_boot();
    SFMPV_ExecServer((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFD_SetMpvCond_runs)
{
    smoke_boot();
    SFD_SetMpvCond((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Create_runs)
{
    smoke_boot();
    SFMPV_Create((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Destroy_runs)
{
    smoke_boot();
    SFMPV_Destroy((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Standby_runs)
{
    smoke_boot();
    SFMPV_Standby((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Start_runs)
{
    smoke_boot();
    SFMPV_Start((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Stop_runs)
{
    smoke_boot();
    SFMPV_Stop((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_Pause_runs)
{
    smoke_boot();
    SFMPV_Pause((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_GetWrite_runs)
{
    smoke_boot();
    SFMPV_GetWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_AddWrite_runs)
{
    smoke_boot();
    SFMPV_AddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_GetRead_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFMPV_GetRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPV_AddRead_runs)
{
    smoke_boot();
    SFMPV_AddRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}
