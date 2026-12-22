/* modules/b_robo/fence.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/fence.c"

#include "src/smoke/smoke.h"

TEST(erobo_fence_stop_runs)
{
    smoke_boot();
    erobo_fence_stop();
    smoke_frames(60);
}

TEST(erobo_fence_start_runs)
{
    smoke_boot();
    erobo_fence_start();
    smoke_frames(60);
}

TEST(erobo_fence_create_runs)
{
    smoke_boot();
    erobo_fence_create();
    smoke_frames(60);
}
