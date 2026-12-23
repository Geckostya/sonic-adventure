/* modules/adv02/handy_key.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/handy_key.c"

#include "src/smoke/smoke.h"

TEST(handy_key_step_runs)
{
    smoke_run(handy_key_step, 60);
}
