/* modules/adv02/final_egg.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/final_egg.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_final_egg_step_runs)
{
    smoke_run(mystic_ruins_final_egg_step, 60);
}

TEST(mystic_ruins_final_way_step_runs)
{
    smoke_run(mystic_ruins_final_way_step, 60);
}
