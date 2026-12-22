/* modules/movie/sdk/sfd_vom.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_vom.c"

#include "src/smoke/smoke.h"

TEST(SFVOM_Init_runs)
{
    smoke_boot();
    SFVOM_Init((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Finish_runs)
{
    smoke_boot();
    SFVOM_Finish((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_ExecServer_runs)
{
    smoke_boot();
    SFVOM_ExecServer(heap_calloc(1, 0x10000), 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Create_runs)
{
    smoke_boot();
    SFVOM_Create((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Destroy_runs)
{
    smoke_boot();
    SFVOM_Destroy((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Standby_runs)
{
    smoke_boot();
    SFVOM_Standby((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Start_runs)
{
    smoke_boot();
    SFVOM_Start((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Stop_runs)
{
    smoke_boot();
    SFVOM_Stop((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_Pause_runs)
{
    smoke_boot();
    SFVOM_Pause((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_GetWrite_runs)
{
    smoke_boot();
    SFVOM_GetWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_AddWrite_runs)
{
    smoke_boot();
    SFVOM_AddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_GetRead_runs)
{
    fault_zeros = 1;
    smoke_boot();
    SFVOM_GetRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFVOM_AddRead_runs)
{
    smoke_boot();
    SFVOM_AddRead(heap_calloc(1, 0x10000), 0, 0, 0);
    smoke_frames(60);
}
