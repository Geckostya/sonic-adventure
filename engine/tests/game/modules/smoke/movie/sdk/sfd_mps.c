/* modules/movie/sdk/sfd_mps.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_mps.c"

#include "src/smoke/smoke.h"

TEST(SFMPS_Init_runs)
{
    smoke_boot();
    SFMPS_Init((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Finish_runs)
{
    smoke_boot();
    SFMPS_Finish((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

/* mps_dec.c's, which finds no header: a stub would leave the results unset */
Sint32 MPS_DecHd(struct mps_handle *mps, Uint8 *buf, Sint32 nbyte, Sint32 *used,
                 Sint32 *dlm)
{
    (void)mps;
    (void)buf;
    (void)nbyte;
    *used = 0;
    *dlm = 0;
    return 0;
}

TEST(SFMPS_ExecServer_runs)
{
    smoke_boot();
    SFMPS_ExecServer((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Create_runs)
{
    smoke_boot();
    SFMPS_Create((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Destroy_runs)
{
    smoke_boot();
    SFMPS_Destroy((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Standby_runs)
{
    smoke_boot();
    SFMPS_Standby((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Start_runs)
{
    smoke_boot();
    SFMPS_Start((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Stop_runs)
{
    smoke_boot();
    SFMPS_Stop((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_Pause_runs)
{
    smoke_boot();
    SFMPS_Pause((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_GetWrite_runs)
{
    smoke_boot();
    SFMPS_GetWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_AddWrite_runs)
{
    smoke_boot();
    SFMPS_AddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_GetRead_runs)
{
    smoke_boot();
    SFMPS_GetRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMPS_AddRead_runs)
{
    smoke_boot();
    SFMPS_AddRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}
