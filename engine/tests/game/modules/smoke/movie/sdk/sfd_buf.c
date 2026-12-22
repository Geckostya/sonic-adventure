/* modules/movie/sdk/sfd_buf.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): SFBUF_InitHn, SFBUF_FixAringBuf */
#include "check.h"

#include "movie/sdk/sfd_buf.c"

#include "src/smoke/smoke.h"

TEST(SFBUF_Init_runs)
{
    smoke_boot();
    SFBUF_Init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_Finish_runs)
{
    smoke_boot();
    SFBUF_Finish((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_RingGetWrite_runs)
{
    smoke_boot();
    SFBUF_RingGetWrite((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_RingAddWrite_runs)
{
    smoke_boot();
    SFBUF_RingAddWrite((void *)&smoke_zeros, 0, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_RingGetRead_runs)
{
    smoke_boot();
    SFBUF_RingGetRead((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_RingAddRead_runs)
{
    smoke_boot();
    SFBUF_RingAddRead((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_RingGetDlm_runs)
{
    smoke_boot();
    SFBUF_RingGetDlm((void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_RingSetDlm_runs)
{
    smoke_boot();
    SFBUF_RingSetDlm((void *)&smoke_zeros, 0, (void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_AringGetWrite_runs)
{
    smoke_boot();
    SFBUF_AringGetWrite((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_AringAddWrite_runs)
{
    smoke_boot();
    SFBUF_AringAddWrite((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_AringGetRead_runs)
{
    smoke_boot();
    SFBUF_AringGetRead((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_AringAddRead_runs)
{
    smoke_boot();
    SFBUF_AringAddRead((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_VfrmGetWrite_runs)
{
    smoke_boot();
    SFBUF_VfrmGetWrite((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_VfrmAddWrite_runs)
{
    smoke_boot();
    SFBUF_VfrmAddWrite((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_VfrmGetRead_runs)
{
    smoke_boot();
    SFBUF_VfrmGetRead((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_VfrmAddRead_runs)
{
    smoke_boot();
    SFBUF_VfrmAddRead((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_TakeBuf_runs)
{
    smoke_boot();
    SFBUF_TakeBuf((void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(SFBUF_SetPrepFlg_runs)
{
    smoke_boot();
    SFBUF_SetPrepFlg((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_GetPrepFlg_runs)
{
    smoke_boot();
    SFBUF_GetPrepFlg((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(SFBUF_SetTermFlg_runs)
{
    smoke_boot();
    SFBUF_SetTermFlg((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(SFBUF_GetTermFlg_runs)
{
    smoke_boot();
    SFBUF_GetTermFlg((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
