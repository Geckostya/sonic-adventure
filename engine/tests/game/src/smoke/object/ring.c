/* src/object/ring.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/ring.c"

#include "src/smoke/smoke.h"

TEST(ring_reset_stagger_runs)
{
    smoke_boot();
    ring_reset_stagger();
    smoke_frames(60);
}

TEST(ring_step_runs)
{
    smoke_run(ring_step, 60);
}

TEST(ring_lose_runs)
{
    smoke_boot();
    ring_lose(0);
    smoke_frames(60);
}

TEST(ring_scatter_runs)
{
    smoke_boot();
    ring_scatter(1.0F, 1.0F, 1.0F, 0);
    smoke_frames(60);
}
