/* modules/stg12/cargo_top.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_top.c"

#include "src/smoke/smoke.h"

TEST(cargo_top_step_runs)
{
    fault_zeros = 1;
    smoke_run(cargo_top_step, 60);
}

TEST(cargo_top_train_step_runs)
{
    fault_zeros = 1;
    smoke_run(cargo_top_train_step, 60);
}
