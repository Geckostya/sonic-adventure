/* modules/stg10/clear_trigger.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/clear_trigger.c"

#include "src/smoke/smoke.h"

TEST(final_clear_trigger_step_runs)
{
    smoke_run(final_clear_trigger_step, 60);
}
