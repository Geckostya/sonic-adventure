/* modules/adv02/workshop.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/workshop.c"

#include "src/smoke/smoke.h"

TEST(workshop_step_runs)
{
    smoke_run(workshop_step, 60);
}
