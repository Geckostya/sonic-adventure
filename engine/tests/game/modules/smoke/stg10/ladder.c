/* modules/stg10/ladder.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/ladder.c"

#include "src/smoke/smoke.h"

TEST(final_ladder_start_runs)
{
    smoke_run(final_ladder_start, 60);
}
