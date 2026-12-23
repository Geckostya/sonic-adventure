/* src/object/dash_ring.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/dash_ring.c"

#include "src/smoke/smoke.h"

TEST(dash_ring_step_runs)
{
    smoke_run(dash_ring_step, 60);
}
