/* modules/movie/sdk/sjrbf_if.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): mwSjRbfInitOvl */
#include "check.h"

#include "movie/sdk/sjrbf_if.c"

#include "src/smoke/smoke.h"

TEST(mwSjRbfFinish_runs)
{
    smoke_boot();
    mwSjRbfFinish();
    smoke_frames(60);
}

TEST(mwSjRbfExecServer_runs)
{
    smoke_boot();
    mwSjRbfExecServer();
    smoke_frames(60);
}
