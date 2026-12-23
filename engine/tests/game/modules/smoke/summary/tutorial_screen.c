/* modules/summary/tutorial_screen.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/tutorial_screen.c"

#include "src/smoke/smoke.h"

TEST(tutorial_screen_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    tutorial_screen_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(tutorial_screen_end_runs)
{
    smoke_boot();
    tutorial_screen_end((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(tutorial_screen_step_runs)
{
    smoke_boot();
    tutorial_screen_step((void *)&smoke_zeros);
    smoke_frames(60);
}
