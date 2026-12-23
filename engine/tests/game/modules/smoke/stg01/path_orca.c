/* modules/stg01/path_orca.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/path_orca.c"

#include "src/smoke/smoke.h"

TEST(path_orca_init_runs)
{
    smoke_run(path_orca_init, 60);
}
