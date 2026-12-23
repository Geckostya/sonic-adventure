/* modules/al_race/confetti.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/confetti.c"

#include "src/smoke/smoke.h"

TEST(confetti_create_runs)
{
    smoke_boot();
    confetti_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(confetti_task_create_runs)
{
    smoke_boot();
    confetti_task_create();
    smoke_frames(60);
}

TEST(confetti_add_runs)
{
    smoke_boot();
    confetti_add((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
