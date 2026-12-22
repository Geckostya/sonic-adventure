/* src/object/ring_group.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/ring_group.c"

#include "src/smoke/smoke.h"

TEST(ring_group_step_runs)
{
    smoke_run(ring_group_step, 60);
}
