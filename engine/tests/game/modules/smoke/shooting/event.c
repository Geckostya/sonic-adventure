/* modules/shooting/event.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/event.c"

#include "src/smoke/smoke.h"

TEST(shooting_event1_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_event1_step, 60);
}

TEST(shooting_event2_step_runs)
{
    fault_zeros = 1;
    smoke_run(shooting_event2_step, 60);
}
