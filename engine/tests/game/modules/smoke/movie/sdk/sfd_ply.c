/* modules/movie/sdk/sfd_ply.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_ply.c"

#include "src/smoke/smoke.h"

TEST(SFPLY_Init_runs)
{
    smoke_boot();
    SFPLY_Init();
    smoke_frames(60);
}

TEST(SFD_VbIn_runs)
{
    smoke_boot();
    SFD_VbIn();
    smoke_frames(60);
}

TEST(SFD_VbOut_runs)
{
    smoke_boot();
    SFD_VbOut();
    smoke_frames(60);
}

TEST(SFD_ExecServer_runs)
{
    smoke_boot();
    SFD_ExecServer();
    smoke_frames(60);
}

TEST(SFPLY_DecideSvrStat_runs)
{
    smoke_boot();
    SFPLY_DecideSvrStat();
    smoke_frames(60);
}

TEST(SFD_Create_runs)
{
    smoke_boot();
    SFD_Create((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFPLY_AddDecPic_runs)
{
    smoke_boot();
    SFPLY_AddDecPic((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFPLY_AddSkipPic_runs)
{
    smoke_boot();
    SFPLY_AddSkipPic((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFD_Destroy_runs)
{
    smoke_boot();
    SFD_Destroy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_Start_runs)
{
    smoke_boot();
    SFD_Start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_Stop_runs)
{
    smoke_boot();
    SFD_Stop((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sfply_ResetHn_runs)
{
    smoke_boot();
    sfply_ResetHn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_GetWritePtr_runs)
{
    smoke_boot();
    SFD_GetWritePtr((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_AddWritePtr_runs)
{
    smoke_boot();
    SFD_AddWritePtr((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFD_TermInput_runs)
{
    smoke_boot();
    SFD_TermInput((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_GetFrm_runs)
{
    smoke_boot();
    SFD_GetFrm((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFD_RelFrm_runs)
{
    smoke_boot();
    SFD_RelFrm((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
