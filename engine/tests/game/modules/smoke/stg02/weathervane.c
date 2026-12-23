/* modules/stg02/weathervane.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg02/weathervane.c"

#include "src/smoke/smoke.h"

TEST(windy_weathervane_step_runs)
{
    smoke_run(windy_weathervane_step, 60);
}
