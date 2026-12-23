/* modules/movie/sdk/sfd_mem.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_mem.c"

#include "src/smoke/smoke.h"

TEST(SFMEM_Init_runs)
{
    smoke_boot();
    SFMEM_Init((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Finish_runs)
{
    smoke_boot();
    SFMEM_Finish((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_ExecServer_runs)
{
    smoke_boot();
    SFMEM_ExecServer((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Create_runs)
{
    smoke_boot();
    SFMEM_Create((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Destroy_runs)
{
    smoke_boot();
    SFMEM_Destroy((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Standby_runs)
{
    smoke_boot();
    SFMEM_Standby((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Start_runs)
{
    smoke_boot();
    SFMEM_Start((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Stop_runs)
{
    smoke_boot();
    SFMEM_Stop((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_Pause_runs)
{
    smoke_boot();
    SFMEM_Pause((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_GetWrite_runs)
{
    smoke_boot();
    SFMEM_GetWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_AddWrite_runs)
{
    smoke_boot();
    SFMEM_AddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_GetRead_runs)
{
    smoke_boot();
    SFMEM_GetRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFMEM_AddRead_runs)
{
    smoke_boot();
    SFMEM_AddRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}
