/* modules/b_e101_r/e101_mk2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/e101_mk2.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    e101_mk2_create();
    smoke_frames(60);
}
