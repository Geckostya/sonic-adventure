/* modules/adv0100/countdown.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/countdown.c"

#include "src/smoke/smoke.h"

TEST(fun_0c92d2a0_runs)
{
    smoke_run(fun_0c92d2a0, 60);
}
