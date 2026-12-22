/* modules/stg06/container.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/container.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_container_step_runs)
{
    smoke_run(sky_deck_container_step, 60);
}

TEST(sky_deck_container_d_step_runs)
{
    smoke_run(sky_deck_container_d_step, 60);
}
