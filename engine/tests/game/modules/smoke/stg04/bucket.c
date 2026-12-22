/* modules/stg04/bucket.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg04/bucket.c"

#include "src/smoke/smoke.h"

TEST(bucket_step_runs)
{
    smoke_run(bucket_step, 60);
}
