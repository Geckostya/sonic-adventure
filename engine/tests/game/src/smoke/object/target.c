/* src/object/target.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/target.c"

#include "src/smoke/smoke.h"

TEST(target_start_runs)
{
    smoke_run(target_start, 60);
}

TEST(target_cleared_runs)
{
    smoke_boot();
    target_cleared(0);
    smoke_frames(60);
}

TEST(target_reset_runs)
{
    smoke_boot();
    target_reset();
    smoke_frames(60);
}
