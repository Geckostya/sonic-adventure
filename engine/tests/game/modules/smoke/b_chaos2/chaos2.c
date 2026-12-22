/* modules/b_chaos2/chaos2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/chaos2.c"

#include "src/smoke/smoke.h"

TEST(chaos2_step_runs)
{
    smoke_run(chaos2_step, 60);
}

TEST(chaos2_music_wait_step_runs)
{
    smoke_run(chaos2_music_wait_step, 60);
}

TEST(chaos2_sky_step_runs)
{
    smoke_run(chaos2_sky_step, 60);
}
