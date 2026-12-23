/* modules/adv00/station_square.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/station_square.c"

#include "src/smoke/smoke.h"

TEST(station_square_step_runs)
{
    smoke_run(station_square_step, 60);
}

TEST(station_square_sky_step_runs)
{
    smoke_run(station_square_sky_step, 60);
}
