/* modules/stg01/orca.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/orca.c"

#include "src/smoke/smoke.h"

TEST(orca_init_runs)
{
    smoke_run(orca_init, 60);
}
