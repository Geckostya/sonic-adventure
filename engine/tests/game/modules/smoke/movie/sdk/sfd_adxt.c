/* modules/movie/sdk/sfd_adxt.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_adxt.c"

#include "src/smoke/smoke.h"

TEST(SFD_SetAdxtPara_runs)
{
    smoke_boot();
    SFD_SetAdxtPara((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFADXT_Init_runs)
{
    smoke_boot();
    SFADXT_Init((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Finish_runs)
{
    smoke_boot();
    SFADXT_Finish((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_ExecServer_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFADXT_ExecServer((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Create_runs)
{
    smoke_boot();
    SFADXT_Create((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Destroy_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFADXT_Destroy((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Standby_runs)
{
    smoke_boot();
    SFADXT_Standby((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Start_runs)
{
    smoke_boot();
    SFADXT_Start((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Stop_runs)
{
    smoke_boot();
    SFADXT_Stop((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_Pause_runs)
{
    smoke_boot();
    SFADXT_Pause((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_GetWrite_runs)
{
    smoke_boot();
    SFADXT_GetWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_AddWrite_runs)
{
    smoke_boot();
    SFADXT_AddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_GetRead_runs)
{
    smoke_boot();
    SFADXT_GetRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFADXT_AddRead_runs)
{
    smoke_boot();
    SFADXT_AddRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}
