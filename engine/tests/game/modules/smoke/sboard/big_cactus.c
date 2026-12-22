/* modules/sboard/big_cactus.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/big_cactus.c"

#include "src/smoke/smoke.h"

TEST(big_cactus_a_step_runs)
{
    smoke_run(big_cactus_a_step, 60);
}

TEST(big_cactus_b_step_runs)
{
    smoke_run(big_cactus_b_step, 60);
}

TEST(big_cactus_c_step_runs)
{
    smoke_run(big_cactus_c_step, 60);
}
