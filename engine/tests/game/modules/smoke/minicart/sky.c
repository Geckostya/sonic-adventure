/* modules/minicart/sky.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/sky.c"

#include "src/smoke/smoke.h"

TEST(cart_sky_step_runs)
{
    smoke_run(cart_sky_step, 60);
}
