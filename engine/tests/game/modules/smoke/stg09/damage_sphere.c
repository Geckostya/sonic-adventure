/* modules/stg09/damage_sphere.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/damage_sphere.c"

#include "src/smoke/smoke.h"

TEST(damage_sphere_step_runs)
{
    smoke_run(damage_sphere_step, 60);
}
