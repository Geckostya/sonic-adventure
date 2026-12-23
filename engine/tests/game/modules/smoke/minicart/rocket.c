/* modules/minicart/rocket.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/rocket.c"

#include "src/smoke/smoke.h"

TEST(twinkle_rocket_step_runs)
{
    smoke_run(twinkle_rocket_step, 60);
}
