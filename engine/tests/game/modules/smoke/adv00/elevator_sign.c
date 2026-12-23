/* modules/adv00/elevator_sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/elevator_sign.c"

#include "src/smoke/smoke.h"

TEST(elevator_sign_init_runs)
{
    smoke_run(elevator_sign_init, 60);
}
