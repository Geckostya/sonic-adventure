/* modules/stg12/cargo_train.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/cargo_train.c"

#include "src/smoke/smoke.h"

TEST(cargo_train_start_runs)
{
    smoke_run(cargo_train_start, 60);
}
