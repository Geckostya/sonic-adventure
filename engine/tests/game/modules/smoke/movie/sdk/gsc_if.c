/* modules/movie/sdk/gsc_if.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwGscInitOvl */
#include "check.h"

#include "movie/sdk/gsc_if.c"

#include "src/smoke/smoke.h"

TEST(mwGscFinish_runs)
{
    smoke_boot();
    mwGscFinish();
    smoke_frames(60);
}

TEST(mwGscExecServer_runs)
{
    smoke_boot();
    mwGscExecServer();
    smoke_frames(60);
}

TEST(mwGscOpenFname_runs)
{
    smoke_boot();
    mwGscOpenFname((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(mwGscOpenRange_runs)
{
    smoke_boot();
    mwGscOpenRange(0, 0, 0);
    smoke_frames(60);
}

TEST(mwGscClose_runs)
{
    smoke_boot();
    mwGscClose((void *)&smoke_zeros);
    smoke_frames(60);
}
