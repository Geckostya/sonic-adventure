/* modules/movie/sdk/sfd_trn.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_trn.c"

#include "src/smoke/smoke.h"

TEST(SFTRN_Init_runs)
{
    smoke_boot();
    SFTRN_Init((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTRN_Finish_runs)
{
    smoke_boot();
    SFTRN_Finish((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTRN_InitHn_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFTRN_InitHn((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFTRN_CallTrSetup_runs)
{
    smoke_boot();
    SFTRN_CallTrSetup(heap_calloc(1, 0x10000), 0);
    smoke_frames(60);
}

TEST(SFTRN_CallTrtTrif_runs)
{
    smoke_boot();
    SFTRN_CallTrtTrif((void *)&smoke_zeros, 0, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFTRN_SetPrepFlg_runs)
{
    smoke_boot();
    SFTRN_SetPrepFlg((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFTRN_GetPrepFlg_runs)
{
    smoke_boot();
    SFTRN_GetPrepFlg((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFTRN_SetTermFlg_runs)
{
    smoke_boot();
    SFTRN_SetTermFlg((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFTRN_GetTermFlg_runs)
{
    smoke_boot();
    SFTRN_GetTermFlg((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
