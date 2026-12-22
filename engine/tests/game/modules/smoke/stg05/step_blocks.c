/* modules/stg05/step_blocks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg05/step_blocks.c"

#include "src/smoke/smoke.h"

TEST(step_blocks_step_runs)
{
    smoke_run(step_blocks_step, 60);
}
