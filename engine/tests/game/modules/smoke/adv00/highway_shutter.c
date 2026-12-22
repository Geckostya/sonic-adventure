/* modules/adv00/highway_shutter.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/highway_shutter.c"

#include "src/smoke/smoke.h"

TEST(highway_shutter_init_runs)
{
    smoke_run(highway_shutter_init, 60);
}
