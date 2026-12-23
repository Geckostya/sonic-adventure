/* src/chaos/start.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "chaos/start.c"

#include "src/smoke/smoke.h"

TEST(chaos_start_runs)
{
    smoke_boot();
    chaos_start();
    smoke_frames(60);
}

TEST(chaos_end_event_runs)
{
    smoke_boot();
    chaos_end_event();
    smoke_frames(60);
}
