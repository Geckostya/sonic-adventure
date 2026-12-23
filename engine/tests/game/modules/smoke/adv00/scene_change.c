/* modules/adv00/scene_change.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/scene_change.c"

#include "src/smoke/smoke.h"

TEST(station_square_scene_change_init_runs)
{
    smoke_run(station_square_scene_change_init, 60);
}
