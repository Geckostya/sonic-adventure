/* modules/stg01/umbrella.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg01/umbrella.c"

#include "src/smoke/smoke.h"

TEST(beach_umbrella_init_runs)
{
    smoke_run(beach_umbrella_init, 60);
}
