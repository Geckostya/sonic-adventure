/* modules/al_garden00/garden.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_garden00/garden.c"

#include "src/smoke/smoke.h"

TEST(station_square_garden_step_runs)
{
    smoke_run(station_square_garden_step, 60);
}
