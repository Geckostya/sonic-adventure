/* modules/movie/sdk/mwsfdsub.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/mwsfdsub.c"

#include "src/smoke/smoke.h"

TEST(mwPlySfdInit_runs)
{
    smoke_boot();
    mwPlySfdInit((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwPlySfdFinish_runs)
{
    smoke_boot();
    mwPlySfdFinish((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdCreate_runs)
{
    smoke_boot();
    mwPlySfdCreate((void *)&smoke_zeros, 0, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwPlySfdDestroy_runs)
{
    smoke_boot();
    mwPlySfdDestroy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwSfdIsSkip_runs)
{
    smoke_boot();
    mwSfdIsSkip((void *)&smoke_zeros, 0, 1, 0);
    smoke_frames(60);
}

TEST(mwPlySfdSetCond_runs)
{
    smoke_boot();
    mwPlySfdSetCond((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdStart_runs)
{
    smoke_boot();
    mwPlySfdStart((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdStop_runs)
{
    smoke_boot();
    mwPlySfdStop((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdGetWritePtr_runs)
{
    smoke_boot();
    mwPlySfdGetWritePtr((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdAddWritePtr_runs)
{
    smoke_boot();
    mwPlySfdAddWritePtr((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(mwPlySfdExecServer_runs)
{
    smoke_boot();
    mwPlySfdExecServer((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdIsEndDec_runs)
{
    smoke_boot();
    mwPlySfdIsEndDec((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdErrFunc_runs)
{
    smoke_boot();
    mwPlySfdErrFunc((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwPlySfdSjInit_runs)
{
    smoke_boot();
    mwPlySfdSjInit();
    smoke_frames(60);
}

TEST(mwPlySfdSjFinish_runs)
{
    smoke_boot();
    mwPlySfdSjFinish();
    smoke_frames(60);
}

TEST(mwPlySfdCreateSj_runs)
{
    smoke_boot();
    mwPlySfdCreateSj();
    smoke_frames(60);
}

TEST(mwPlySfdSjDestroy_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwPlySfdSjDestroy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySfdSjCopyToSfd_runs)
{
    smoke_boot();
    mwPlySfdSjCopyToSfd((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwPlySetAudioSw_runs)
{
    smoke_boot();
    mwPlySetAudioSw((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
