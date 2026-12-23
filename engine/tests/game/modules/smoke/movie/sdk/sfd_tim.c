/* modules/movie/sdk/sfd_tim.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_tim.c"

#include "src/smoke/smoke.h"

TEST(SFTIM_Init_runs)
{
    smoke_boot();
    SFTIM_Init((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFTIM_Finish_runs)
{
    smoke_boot();
    SFTIM_Finish((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTIM_InitHn_runs)
{
    smoke_boot();
    SFTIM_InitHn((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTIM_UpdateItime_runs)
{
    smoke_boot();
    SFTIM_UpdateItime((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFTIM_GetNextItime_runs)
{
    smoke_boot();
    SFTIM_GetNextItime((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTIM_CntupVbIn_runs)
{
    smoke_boot();
    SFTIM_CntupVbIn();
    smoke_frames(60);
}

TEST(SFD_GetTime_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFD_GetTime((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTIM_GetTime_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFTIM_GetTime((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTIM_ChkRegularTime_runs)
{
    smoke_boot();
    SFTIM_ChkRegularTime((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_OutUsrFrmSync_runs)
{
    smoke_boot();
    SFD_OutUsrFrmSync((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_SetUsrIsSkipFn_runs)
{
    smoke_boot();
    SFD_SetUsrIsSkipFn((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFD_IsDispTime_runs)
{
    smoke_boot();
    SFD_IsDispTime(0, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFD_SetUsrTimeFn_runs)
{
    smoke_boot();
    SFD_SetUsrTimeFn((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFTIM_SetTimeFn_runs)
{
    smoke_boot();
    SFTIM_SetTimeFn((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFTIM_SetMasterTimeFn_runs)
{
    smoke_boot();
    SFTIM_SetMasterTimeFn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTIM_Tc2Time_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFTIM_Tc2Time((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
