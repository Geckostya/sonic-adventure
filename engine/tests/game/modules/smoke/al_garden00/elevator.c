/* modules/al_garden00/elevator.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_garden00/elevator.c"

#include "src/smoke/smoke.h"

TEST(elevator_init_runs)
{
    fault_zeros = 1;
    smoke_run(elevator_init, 60);
}
