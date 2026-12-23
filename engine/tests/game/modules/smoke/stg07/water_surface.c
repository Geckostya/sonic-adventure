/* modules/stg07/water_surface.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/water_surface.c"

#include "src/smoke/smoke.h"

TEST(water_surface_step_runs)
{
    smoke_run(water_surface_step, 60);
}
