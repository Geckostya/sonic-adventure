/* modules/movie/sdk/mps_lib.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mps_lib.c"

#include "src/smoke/smoke.h"

TEST(MPS_Init_runs)
{
    smoke_boot();
    MPS_Init(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpslib_InitLibWork_runs)
{
    smoke_boot();
    mpslib_InitLibWork(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPS_Finish_runs)
{
    fault_zeros = 1;
    smoke_boot();
    MPS_Finish();
    smoke_frames(60);
}

TEST(mpslib_InitErr_runs)
{
    smoke_boot();
    mpslib_InitErr((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPSLIB_InitErrInf_runs)
{
    smoke_boot();
    MPSLIB_InitErrInf((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPSLIB_SetErr_runs)
{
    smoke_boot();
    MPSLIB_SetErr((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mpslib_SetErrSub_runs)
{
    smoke_boot();
    mpslib_SetErrSub((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(MPS_SetErrFn_runs)
{
    smoke_boot();
    MPS_SetErrFn((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mpslib_SetErrFnSub_runs)
{
    smoke_boot();
    mpslib_SetErrFnSub((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPS_GetErrInf_runs)
{
    smoke_boot();
    MPS_GetErrInf((void *)&smoke_zeros, (void *)&smoke_zeros.bytes[0x2000]);
    smoke_frames(60);
}

TEST(MPSLIB_CheckHn_runs)
{
    smoke_boot();
    MPSLIB_CheckHn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPS_Create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    MPS_Create();
    smoke_frames(60);
}

TEST(mpslib_SearchFreeHn_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mpslib_SearchFreeHn();
    smoke_frames(60);
}

TEST(mpslib_InitHn_runs)
{
    smoke_boot();
    mpslib_InitHn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(MPS_Destroy_runs)
{
    smoke_boot();
    MPS_Destroy((void *)&smoke_zeros);
    smoke_frames(60);
}
