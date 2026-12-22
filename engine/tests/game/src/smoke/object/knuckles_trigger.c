/* src/object/knuckles_trigger.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/knuckles_trigger.c"

#include "src/smoke/smoke.h"

TEST(knuckles_trigger_start_runs)
{
    smoke_run(knuckles_trigger_start, 60);
}
