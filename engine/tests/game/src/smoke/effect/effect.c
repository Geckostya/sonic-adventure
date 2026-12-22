/* src/effect/effect.c smoke: each exported function, a task function as a
 * placed root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt):
 * invincibility_start */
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
