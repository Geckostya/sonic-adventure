/* modules/stg01/pier.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/pier.c"

#include "src/smoke/smoke.h"

TEST(beach_pier_init_runs)
{
    smoke_run(beach_pier_init, 60);
}
