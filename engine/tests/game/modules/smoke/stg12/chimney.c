/* modules/stg12/chimney.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/chimney.c"

#include "src/smoke/smoke.h"

TEST(chimney_step_runs)
{
    smoke_run(chimney_step, 60);
}
