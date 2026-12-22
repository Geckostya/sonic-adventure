/* modules/sboard/small_cactus.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/small_cactus.c"

#include "src/smoke/smoke.h"

TEST(small_cactus_a_step_runs)
{
    smoke_run(small_cactus_a_step, 60);
}

TEST(small_cactus_b_step_runs)
{
    smoke_run(small_cactus_b_step, 60);
}
