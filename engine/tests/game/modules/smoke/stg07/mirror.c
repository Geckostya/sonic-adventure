/* modules/stg07/mirror.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/mirror.c"

#include "src/smoke/smoke.h"

TEST(mirror_step_runs)
{
    smoke_run(mirror_step, 60);
}

TEST(mirror_snake_step_runs)
{
    smoke_run(mirror_snake_step, 60);
}

TEST(big_mirror_step_runs)
{
    smoke_run(big_mirror_step, 60);
}

TEST(ruin_act1_fog_step_runs)
{
    smoke_run(ruin_act1_fog_step, 60);
}

TEST(fog_switch_step_runs)
{
    smoke_run(fog_switch_step, 60);
}

TEST(fog_light_step_runs)
{
    smoke_run(fog_light_step, 60);
}

TEST(hoghasira_step_runs)
{
    smoke_run(hoghasira_step, 60);
}
