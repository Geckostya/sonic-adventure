/* modules/movie/sdk/gsc_sj.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/gsc_sj.c"

#include "src/smoke/smoke.h"

TEST(mwGscSjGetFreeBsize_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscSjGetFreeBsize(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSjGetDataBsize_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscSjGetDataBsize(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSjIsGetFreeChunk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscSjIsGetFreeChunk(0, 0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSjGetFreeChunk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscSjGetFreeChunk(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSjPutDataChunk_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscSjPutDataChunk(0, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSjUngetFreeChunk_runs)
{
    smoke_boot();
    mwGscSjUngetFreeChunk(0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mwGscSjReset_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mwGscSjReset(0);
    smoke_frames(60);
}
