/* src/object/sample.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/sample.c"

#include "src/smoke/smoke.h"

TEST(sample_small_start_runs)
{
    smoke_run(sample_small_start, 60);
}

TEST(sample_medium_start_runs)
{
    smoke_run(sample_medium_start, 60);
}

TEST(sample_large_start_runs)
{
    smoke_run(sample_large_start, 60);
}

TEST(sample_shake_start_runs)
{
    smoke_run(sample_shake_start, 60);
}
