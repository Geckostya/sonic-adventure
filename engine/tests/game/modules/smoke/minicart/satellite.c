/* modules/minicart/satellite.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "minicart/satellite.c"

#include "src/smoke/smoke.h"

TEST(satellite_step_runs)
{
    smoke_run(satellite_step, 60);
}
