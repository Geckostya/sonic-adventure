/* src/object/clear_trigger.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/clear_trigger.c"

#include "src/smoke/smoke.h"

TEST(clear_trigger_step_runs)
{
    smoke_run(clear_trigger_step, 60);
}
