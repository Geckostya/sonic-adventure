/* modules/stg01/path_orca_trigger.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/path_orca_trigger.c"

#include "src/smoke/smoke.h"

TEST(path_orca_trigger_init_runs)
{
    smoke_run(path_orca_trigger_init, 60);
}
