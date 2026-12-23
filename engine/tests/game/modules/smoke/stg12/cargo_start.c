/* modules/stg12/cargo_start.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_start.c"

#include "src/smoke/smoke.h"

TEST(cargo_start_step_runs)
{
    smoke_run(cargo_start_step, 60);
}
