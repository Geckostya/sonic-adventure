/* modules/stg10/container.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/container.c"

#include "src/smoke/smoke.h"

TEST(final_container_step_runs)
{
    smoke_run(final_container_step, 60);
}
