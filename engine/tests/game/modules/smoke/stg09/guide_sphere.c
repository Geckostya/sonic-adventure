/* modules/stg09/guide_sphere.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/guide_sphere.c"

#include "src/smoke/smoke.h"

TEST(guide_sphere_step_runs)
{
    smoke_run(guide_sphere_step, 60);
}
