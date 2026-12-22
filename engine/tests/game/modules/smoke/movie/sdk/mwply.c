/* modules/movie/sdk/mwply.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mwply.c"

#include "src/smoke/smoke.h"

TEST(mwPlyStartFrame_runs)
{
    smoke_boot();
    mwPlyStartFrame();
    smoke_frames(60);
}

TEST(mwPlyEntryErrFunc_runs)
{
    smoke_boot();
    mwPlyEntryErrFunc(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlyExecServer_runs)
{
    smoke_boot();
    mwPlyExecServer();
    smoke_frames(60);
}

TEST(mwPlyInitSystem_runs)
{
    smoke_boot();
    mwPlyInitSystem();
    smoke_frames(60);
}

TEST(mwPlyExitSystem_runs)
{
    smoke_boot();
    mwPlyExitSystem();
    smoke_frames(60);
}
