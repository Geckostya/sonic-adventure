/* modules/stg08/big_icicle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/big_icicle.c"

#include "src/smoke/smoke.h"

TEST(big_icicle_landed_runs)
{
    smoke_boot();
    big_icicle_landed();
    smoke_frames(60);
}

TEST(big_icicle_ring_runs)
{
    fault_zeros = 1;
    smoke_boot();
    big_icicle_ring((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, 1.0F, 1, 1.0F);
    smoke_frames(60);
}

TEST(big_icicle_step_runs)
{
    fault_zeros = 1;
    smoke_run(big_icicle_step, 60);
}

TEST(futa_m_step_runs)
{
    fault_zeros = 1;
    smoke_run(futa_m_step, 60);
}

TEST(futa_m2_step_runs)
{
    fault_zeros = 1;
    smoke_run(futa_m2_step, 60);
}

TEST(futa_l_step_runs)
{
    fault_zeros = 1;
    smoke_run(futa_l_step, 60);
}
