/* modules/movie/sdk/sfd_lib.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_lib.c"

#include "src/smoke/smoke.h"

TEST(SFD_Init_runs)
{
    smoke_boot();
    SFD_Init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_Finish_runs)
{
    smoke_boot();
    SFD_Finish();
    smoke_frames(60);
}

TEST(SFLIB_InitErrInf_runs)
{
    smoke_boot();
    SFLIB_InitErrInf((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFLIB_SetErr_runs)
{
    smoke_boot();
    SFLIB_SetErr((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFD_SetErrFn_runs)
{
    smoke_boot();
    SFD_SetErrFn((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_GetErrInf_runs)
{
    smoke_boot();
    SFD_GetErrInf((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFLIB_CheckHn_runs)
{
    smoke_boot();
    SFLIB_CheckHn((void *)&smoke_zeros);
    smoke_frames(60);
}
