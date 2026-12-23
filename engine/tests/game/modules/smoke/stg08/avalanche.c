/* modules/stg08/avalanche.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/avalanche.c"

#include "src/smoke/smoke.h"

TEST(avalanche_step_runs)
{
    smoke_run(avalanche_step, 60);
}
