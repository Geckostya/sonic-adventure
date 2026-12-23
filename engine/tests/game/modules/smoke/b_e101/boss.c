/* modules/b_e101/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101/boss.c"

#include "src/smoke/smoke.h"

TEST(e101_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    e101_create();
    smoke_frames(60);
}
