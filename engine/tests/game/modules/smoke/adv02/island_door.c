/* modules/adv02/island_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/island_door.c"

#include "src/smoke/smoke.h"

TEST(island_door_step_runs)
{
    smoke_run(island_door_step, 60);
}
