/* modules/shooting/shot.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/shot.c"

#include "src/smoke/smoke.h"

TEST(shooting_shot_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_shot_step, 60);
}

TEST(missile_trail_runs)
{
    smoke_run(missile_trail, 60);
}
