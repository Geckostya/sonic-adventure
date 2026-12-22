/* modules/stg04/traffic.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/traffic.c"

#include "src/smoke/smoke.h"

TEST(traffic_step_runs)
{
    smoke_run(traffic_step, 60);
}
