/* modules/adv02/station_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/station_door.c"

#include "src/smoke/smoke.h"

TEST(station_door_step_runs)
{
    smoke_run(station_door_step, 60);
}
