/* modules/adv03/palm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/palm.c"

#include "src/smoke/smoke.h"

TEST(palm_step_runs)
{
    smoke_run(palm_step, 60);
}
