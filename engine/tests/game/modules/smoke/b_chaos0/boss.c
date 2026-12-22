/* modules/b_chaos0/boss.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos0/boss.c"

#include "src/smoke/smoke.h"

TEST(chaos0_create_runs)
{
    smoke_boot();
    chaos0_create();
    smoke_frames(60);
}
