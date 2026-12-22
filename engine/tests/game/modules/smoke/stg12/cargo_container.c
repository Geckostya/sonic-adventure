/* modules/stg12/cargo_container.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_container.c"

#include "src/smoke/smoke.h"

TEST(cargo_container_step_runs)
{
    smoke_run(cargo_container_step, 60);
}

TEST(cargo_container_train_step_runs)
{
    smoke_run(cargo_container_train_step, 60);
}
