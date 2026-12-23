/* modules/adv00/folding_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/folding_door.c"

#include "src/smoke/smoke.h"

TEST(folding_door_init_runs)
{
    fault_zeros = 1;
    smoke_run(folding_door_init, 60);
}
