/* modules/stg07/textures.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/textures.c"

#include "src/smoke/smoke.h"

TEST(ruin_act0_textures_step_runs)
{
    smoke_run(ruin_act0_textures_step, 60);
}

TEST(ruin_act1_textures_step_runs)
{
    smoke_run(ruin_act1_textures_step, 60);
}

TEST(ruin_act2_textures_step_runs)
{
    smoke_run(ruin_act2_textures_step, 60);
}
