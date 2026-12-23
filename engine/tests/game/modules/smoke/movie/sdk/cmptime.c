/* modules/movie/sdk/cmptime.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "movie/sdk/cmptime.c"

#include "src/smoke/smoke.h"

TEST(UTY_CmpTime_runs)
{
    smoke_boot();
    UTY_CmpTime(0, 0, 0, 0);
    smoke_frames(60);
}
