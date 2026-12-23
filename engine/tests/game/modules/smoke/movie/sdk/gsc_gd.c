/* modules/movie/sdk/gsc_gd.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/gsc_gd.c"

#include "src/smoke/smoke.h"

TEST(mwGscGdOpenFname_runs)
{
    smoke_boot();
    mwGscGdOpenFname((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdOpenRange_runs)
{
    smoke_boot();
    mwGscGdOpenRange(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdClose_runs)
{
    smoke_boot();
    mwGscGdClose((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdStop_runs)
{
    smoke_boot();
    mwGscGdStop((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdReqRd_runs)
{
    smoke_boot();
    mwGscGdReqRd((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdGetNumRd_runs)
{
    smoke_boot();
    mwGscGdGetNumRd((void *)&smoke_zeros, 0, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdGetGdfsStat_runs)
{
    smoke_boot();
    mwGscGdGetGdfsStat((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdIsComplete_runs)
{
    smoke_boot();
    mwGscGdIsComplete((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscGdSeek_runs)
{
    smoke_boot();
    mwGscGdSeek((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwGscGdExecServer_runs)
{
    smoke_boot();
    mwGscGdExecServer();
    smoke_frames(60);
}

TEST(gscGdLock_runs)
{
    smoke_boot();
    gscGdLock();
    smoke_frames(60);
}

TEST(gscGdUnlock_runs)
{
    smoke_boot();
    gscGdUnlock(0);
    smoke_frames(60);
}
