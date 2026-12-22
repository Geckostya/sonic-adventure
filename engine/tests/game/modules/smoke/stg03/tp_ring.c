/* modules/stg03/tp_ring.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg03/tp_ring.c"

#include "src/smoke/smoke.h"

TEST(tp_ring_step_runs)
{
    smoke_run(tp_ring_step, 60);
}
