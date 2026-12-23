/* modules/b_e101_r/files.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/files.c"

#include "src/smoke/smoke.h"

TEST(e101_r_load_runs)
{
    smoke_boot();
    e101_r_load();
    smoke_frames(60);
}

TEST(e101_r_release_runs)
{
    smoke_boot();
    e101_r_release();
    smoke_frames(60);
}
