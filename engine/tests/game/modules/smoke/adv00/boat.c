/* modules/adv00/boat.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/boat.c"

#include "src/smoke/smoke.h"

TEST(station_square_boat_init_runs)
{
    smoke_run(station_square_boat_init, 60);
}
