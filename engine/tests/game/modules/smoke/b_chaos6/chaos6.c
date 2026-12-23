/* modules/b_chaos6/chaos6.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos6/chaos6.c"

#include "src/smoke/smoke.h"

TEST(chaos6_step_runs)
{
    smoke_run(chaos6_step, 60);
}

TEST(chaos6_music_wait_step_runs)
{
    smoke_run(chaos6_music_wait_step, 60);
}
