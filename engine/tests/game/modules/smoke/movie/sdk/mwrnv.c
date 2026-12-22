/* modules/movie/sdk/mwrnv.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwRnvStart */
#include "check.h"

#include "movie/sdk/mwrnv.c"

#include "src/smoke/smoke.h"

TEST(mwRnvLockCs_runs)
{
    smoke_boot();
    mwRnvLockCs((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvUnlockCs_runs)
{
    smoke_boot();
    mwRnvUnlockCs((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvInit_runs)
{
    smoke_boot();
    mwRnvInit();
    smoke_frames(60);
}

TEST(mwRnvFinish_runs)
{
    smoke_boot();
    mwRnvFinish();
    smoke_frames(60);
}

TEST(mwRnvCreate_runs)
{
    smoke_boot();
    mwRnvCreate((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvDestroy_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwRnvDestroy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvStop_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwRnvStop((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwlRnvExecOne_runs)
{
    smoke_boot();
    mwlRnvExecOne((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvExecServer_runs)
{
    smoke_boot();
    mwRnvExecServer();
    smoke_frames(60);
}

TEST(mwRnvLoad_runs)
{
    smoke_boot();
    mwRnvLoad((void *)&smoke_zeros, (void *)&smoke_zeros, 1, 0);
    smoke_frames(60);
}

TEST(mwRnvEntryDrawCallbackFn_runs)
{
    smoke_boot();
    mwRnvEntryDrawCallbackFn((void *)&smoke_zeros, (void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwRnvEntryDispCallbackFn_runs)
{
    smoke_boot();
    mwRnvEntryDispCallbackFn((void *)&smoke_zeros, (void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}
