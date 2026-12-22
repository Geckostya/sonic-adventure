/* src/effect/effect.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/effect.c"

#include "src/smoke/smoke.h"

TEST(magnetic_barrier_start_runs)
{
    smoke_run(magnetic_barrier_start, 60);
}

TEST(barrier_start_runs)
{
    smoke_run(barrier_start, 60);
}

TEST(invincibility_start_runs)
{
    fault_zeros = 1;
    smoke_run(invincibility_start, 60);
}
