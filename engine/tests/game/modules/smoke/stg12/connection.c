/* modules/stg12/connection.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/connection.c"

#include "src/smoke/smoke.h"

TEST(connection_step_runs)
{
    smoke_run(connection_step, 60);
}

TEST(connection_train_step_runs)
{
    smoke_run(connection_train_step, 60);
}
