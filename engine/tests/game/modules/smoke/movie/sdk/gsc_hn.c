/* modules/movie/sdk/gsc_hn.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/gsc_hn.c"

#include "src/smoke/smoke.h"

TEST(mwGscGetStat_runs)
{
    smoke_boot();
    mwGscGetStat((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetCurOfst_runs)
{
    smoke_boot();
    mwGscGetCurOfst((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetStmSize_runs)
{
    smoke_boot();
    mwGscGetStmSize((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetSjHn_runs)
{
    smoke_boot();
    mwGscGetSjHn((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetFlowLimit_runs)
{
    smoke_boot();
    mwGscGetFlowLimit((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetRdSct_runs)
{
    smoke_boot();
    mwGscGetRdSct((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetTrSct_runs)
{
    smoke_boot();
    mwGscGetTrSct((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSetFlowLimit_runs)
{
    smoke_boot();
    mwGscSetFlowLimit((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(mwGscSetRdSct_runs)
{
    smoke_boot();
    mwGscSetRdSct((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwGscSetTrSct_runs)
{
    smoke_boot();
    mwGscSetTrSct((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwGscSetOfstRange_runs)
{
    smoke_boot();
    mwGscSetOfstRange((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(mwGscIsHnNull_runs)
{
    smoke_boot();
    mwGscIsHnNull((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGetGdfsHn_runs)
{
    smoke_boot();
    mwGscGetGdfsHn((void *)&smoke_zeros);
    smoke_frames(60);
}
