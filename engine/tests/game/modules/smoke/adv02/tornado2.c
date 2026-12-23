/* modules/adv02/tornado2.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/tornado2.c"

#include "src/smoke/smoke.h"

TEST(tornado2_step_runs)
{
    smoke_run(tornado2_step, 60);
}
