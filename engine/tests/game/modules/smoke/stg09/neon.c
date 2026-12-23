/* modules/stg09/neon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/neon.c"

#include "src/smoke/smoke.h"

TEST(neon_star_step_runs)
{
    smoke_run(neon_star_step, 60);
}

TEST(neon_arrow_step_runs)
{
    smoke_run(neon_arrow_step, 60);
}

TEST(neon_lights_step_runs)
{
    smoke_run(neon_lights_step, 60);
}
