/* src/draw/light.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/light.c"

#include "src/smoke/smoke.h"

TEST(light_stage_step_runs)
{
    fault_zeros = 1;
    smoke_run(light_stage_step, 60);
}

TEST(light_create_runs)
{
    smoke_boot();
    light_create(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
