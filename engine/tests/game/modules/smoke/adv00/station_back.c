/* modules/adv00/station_back.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/station_back.c"

#include "src/smoke/smoke.h"

TEST(station_back_init_runs)
{
    smoke_run(station_back_init, 60);
}
