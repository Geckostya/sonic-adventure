/* modules/stg12/e105.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg12/e105.c"

#include "src/smoke/smoke.h"

TEST(e105_start_runs)
{
    smoke_run(e105_start, 60);
}
