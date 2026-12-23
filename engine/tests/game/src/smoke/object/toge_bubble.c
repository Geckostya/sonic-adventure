/* src/object/toge_bubble.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/toge_bubble.c"

#include "src/smoke/smoke.h"

TEST(toge_init_runs)
{
    fault_zeros = 1;
    smoke_run(toge_init, 60);
}

TEST(bubble_init_runs)
{
    smoke_run(bubble_init, 60);
}

TEST(bubble_stream_init_runs)
{
    smoke_run(bubble_stream_init, 60);
}
