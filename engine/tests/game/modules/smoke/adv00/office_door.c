/* modules/adv00/office_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/office_door.c"

#include "src/smoke/smoke.h"

TEST(office_door_init_runs)
{
    fault_zeros = 1;
    smoke_run(office_door_init, 60);
}
