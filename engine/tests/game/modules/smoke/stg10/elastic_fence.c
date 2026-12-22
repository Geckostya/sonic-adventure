/* modules/stg10/elastic_fence.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/elastic_fence.c"

#include "src/smoke/smoke.h"

TEST(elastic_fence_start_runs)
{
    fault_zeros = 1;
    smoke_run(elastic_fence_start, 60);
}
