/* src/object/toge_bubble.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): toge_init */
#include "check.h"

#include "object/toge_bubble.c"

#include "src/smoke/smoke.h"

TEST(bubble_init_runs)
{
    smoke_run(bubble_init, 60);
}

TEST(bubble_stream_init_runs)
{
    smoke_run(bubble_stream_init, 60);
}
