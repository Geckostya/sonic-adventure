/* modules/adv03/well.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/well.c"

#include "src/smoke/smoke.h"

TEST(well_step_runs)
{
    smoke_run(well_step, 60);
}
