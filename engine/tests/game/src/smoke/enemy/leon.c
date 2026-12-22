/* src/enemy/leon.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/leon.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(leon_start_runs)
{
    fault_zeros = 1;
    smoke_run(leon_start, 60);
}

TEST(leon_collide_runs)
{
    smoke_boot();
    leon_collide(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
