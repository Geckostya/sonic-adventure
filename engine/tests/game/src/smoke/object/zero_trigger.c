/* src/object/zero_trigger.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/zero_trigger.c"

#include "src/smoke/smoke.h"

TEST(zero_trigger_start_runs)
{
    smoke_run(zero_trigger_start, 60);
}
