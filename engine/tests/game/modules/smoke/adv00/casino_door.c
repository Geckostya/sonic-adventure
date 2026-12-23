/* modules/adv00/casino_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/casino_door.c"

#include "src/smoke/smoke.h"

TEST(casino_door_init_runs)
{
    smoke_run(casino_door_init, 60);
}
