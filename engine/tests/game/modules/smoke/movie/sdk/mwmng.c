/* modules/movie/sdk/mwmng.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mwmng.c"

#include "src/smoke/smoke.h"

TEST(mwlMngLockCs_runs)
{
    smoke_boot();
    mwlMngLockCs((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwlMngUnlockCs_runs)
{
    smoke_boot();
    mwlMngUnlockCs((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngEntryErrFn_runs)
{
    smoke_boot();
    mwMngEntryErrFn((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngError_runs)
{
    smoke_boot();
    mwMngError((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngEntryServerFunc_runs)
{
    smoke_boot();
    mwMngEntryServerFunc((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngDeleteServerFunc_runs)
{
    smoke_boot();
    mwMngDeleteServerFunc((void *)smoke_noop);
    smoke_frames(60);
}

TEST(mwMngExecServer_runs)
{
    smoke_boot();
    mwMngExecServer();
    smoke_frames(60);
}

TEST(mwMngEntryVsyncFunc_runs)
{
    smoke_boot();
    mwMngEntryVsyncFunc((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngDeleteVsyncFunc_runs)
{
    smoke_boot();
    mwMngDeleteVsyncFunc((void *)smoke_noop);
    smoke_frames(60);
}

TEST(mwMngVsync_runs)
{
    smoke_boot();
    mwMngVsync((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngEntryStartFrameFunc_runs)
{
    smoke_boot();
    mwMngEntryStartFrameFunc((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwMngDeleteStartFrameFunc_runs)
{
    smoke_boot();
    mwMngDeleteStartFrameFunc((void *)smoke_noop);
    smoke_frames(60);
}

TEST(mwMngStartFrame_runs)
{
    smoke_boot();
    mwMngStartFrame();
    smoke_frames(60);
}

TEST(mwMngInit_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwMngInit();
    smoke_frames(60);
}

TEST(mwMngFinish_runs)
{
    smoke_boot();
    mwMngFinish();
    smoke_frames(60);
}
