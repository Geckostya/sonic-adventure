/* modules/movie/sdk/sfd_set.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_set.c"

#include "src/smoke/smoke.h"

TEST(SFD_GetSvrStat_runs)
{
    smoke_boot();
    SFD_GetSvrStat();
    smoke_frames(60);
}

TEST(SFD_GetHnStat_runs)
{
    smoke_boot();
    SFD_GetHnStat((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_SetCond_runs)
{
    smoke_boot();
    SFD_SetCond((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFSET_SetCond_runs)
{
    smoke_boot();
    SFSET_SetCond((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFD_GetCond_runs)
{
    smoke_boot();
    SFD_GetCond((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFSET_GetCond_runs)
{
    smoke_boot();
    SFSET_GetCond((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFD_GetMvInf_runs)
{
    smoke_boot();
    SFD_GetMvInf((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_GetPlyInf_runs)
{
    smoke_boot();
    SFD_GetPlyInf((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_SetAutoVideo_runs)
{
    smoke_boot();
    SFD_SetAutoVideo((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFD_SetAutoAudio_runs)
{
    smoke_boot();
    SFD_SetAutoAudio((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
