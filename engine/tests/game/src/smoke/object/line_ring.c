/* src/object/line_ring.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/line_ring.c"

#include "src/smoke/smoke.h"

TEST(line_ring_init_runs)
{
    smoke_run(line_ring_init, 60);
}
