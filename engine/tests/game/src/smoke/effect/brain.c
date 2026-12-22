/* src/effect/brain.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "effect/brain.c"

#include "src/smoke/smoke.h"

TEST(brain_once_step_runs)
{
    smoke_run(brain_once_step, 60);
}

TEST(brain_create_runs)
{
    smoke_boot();
    brain_create(smoke_task(smoke_idle), 1.0F, (void *)&smoke_zeros,
                 (void *)&smoke_zeros);
    smoke_frames(60);
}
