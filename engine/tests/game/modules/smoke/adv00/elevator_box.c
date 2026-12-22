/* modules/adv00/elevator_box.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/elevator_box.c"

#include "src/smoke/smoke.h"

TEST(elevator_box_in_init_runs)
{
    fault_zeros = 1;
    smoke_run(elevator_box_in_init, 60);
}

TEST(elevator_box_out_init_runs)
{
    smoke_run(elevator_box_out_init, 60);
}
