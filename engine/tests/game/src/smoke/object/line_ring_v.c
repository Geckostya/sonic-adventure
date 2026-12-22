/* src/object/line_ring_v.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/line_ring_v.c"

#include "src/smoke/smoke.h"

TEST(line_ring_v_init_runs)
{
    smoke_run(line_ring_v_init, 60);
}
