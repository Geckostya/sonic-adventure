/* modules/adv00/egg_stand.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/egg_stand.c"

#include "src/smoke/smoke.h"

TEST(station_square_egg_stand_init_runs)
{
    smoke_run(station_square_egg_stand_init, 60);
}
