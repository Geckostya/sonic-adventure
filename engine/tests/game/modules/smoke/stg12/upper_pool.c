/* modules/stg12/upper_pool.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/upper_pool.c"

#include "src/smoke/smoke.h"

TEST(shelter_upper_pool_start_runs)
{
    smoke_run(shelter_upper_pool_start, 60);
}
