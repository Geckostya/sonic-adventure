/* modules/minicart/ship.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/ship.c"

#include "src/smoke/smoke.h"

TEST(ship_step_runs)
{
    smoke_run(ship_step, 60);
}
