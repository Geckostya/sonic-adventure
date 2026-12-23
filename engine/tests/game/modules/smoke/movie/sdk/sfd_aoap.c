/* modules/movie/sdk/sfd_aoap.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/sfd_aoap.c"

#include "src/smoke/smoke.h"

TEST(SFAOAP_Init_runs)
{
    smoke_boot();
    SFAOAP_Init((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Finish_runs)
{
    smoke_boot();
    SFAOAP_Finish((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_ExecServer_runs)
{
    smoke_boot();
    SFAOAP_ExecServer(heap_calloc(1, 0x10000), 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Create_runs)
{
    smoke_boot();
    SFAOAP_Create((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Destroy_runs)
{
    smoke_boot();
    SFAOAP_Destroy((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Standby_runs)
{
    smoke_boot();
    SFAOAP_Standby((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Start_runs)
{
    smoke_boot();
    SFAOAP_Start((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Stop_runs)
{
    smoke_boot();
    SFAOAP_Stop((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_Pause_runs)
{
    smoke_boot();
    SFAOAP_Pause((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_GetWrite_runs)
{
    smoke_boot();
    SFAOAP_GetWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_AddWrite_runs)
{
    smoke_boot();
    SFAOAP_AddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_GetRead_runs)
{
    smoke_boot();
    SFAOAP_GetRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFAOAP_AddRead_runs)
{
    smoke_boot();
    SFAOAP_AddRead((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}
