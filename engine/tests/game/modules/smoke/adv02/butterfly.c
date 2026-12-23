/* modules/adv02/butterfly.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/butterfly.c"

#include "src/smoke/smoke.h"

TEST(butterfly_step_runs)
{
    smoke_run(butterfly_step, 60);
}
