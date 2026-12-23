/* modules/adv00/container.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/container.c"

#include "src/smoke/smoke.h"

TEST(station_square_container_init_runs)
{
    smoke_run(station_square_container_init, 60);
}
