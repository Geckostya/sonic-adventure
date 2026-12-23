/* modules/summary/summary.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "summary/summary.c"

#include "src/smoke/smoke.h"

TEST(summary_start_runs)
{
    smoke_boot();
    summary_start((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(summary_end_runs)
{
    smoke_boot();
    summary_end((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(summary_step_runs)
{
    smoke_boot();
    summary_step((void *)&smoke_zeros);
    smoke_frames(60);
}
