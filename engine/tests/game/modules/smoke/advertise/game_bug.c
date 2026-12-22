/* modules/advertise/game_bug.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/game_bug.c"

#include "src/smoke/smoke.h"

TEST(game_bug_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    game_bug_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(game_bug_destroy_runs)
{
    smoke_boot();
    game_bug_destroy();
    smoke_frames(60);
}
