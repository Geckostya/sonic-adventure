/* modules/adv00/twinkle_elevator.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/twinkle_elevator.c"

#include "src/smoke/smoke.h"

TEST(twinkle_elevator_init_runs)
{
    fault_zeros = 1;
    smoke_run(twinkle_elevator_init, 60);
}
