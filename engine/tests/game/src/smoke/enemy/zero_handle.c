/* src/enemy/zero_handle.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/zero_handle.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(zero_init_runs)
{
    smoke_boot();
    zero_init();
    smoke_frames(60);
}

TEST(zero_appear_runs)
{
    smoke_boot();
    zero_appear((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(zero_kill_runs)
{
    smoke_boot();
    zero_kill();
    smoke_frames(60);
}

TEST(zero_leave_runs)
{
    smoke_boot();
    zero_leave();
    smoke_frames(60);
}

TEST(zero_exists_runs)
{
    smoke_boot();
    zero_exists();
    smoke_frames(60);
}

TEST(zero_get_pos_runs)
{
    smoke_boot();
    zero_get_pos((void *)&smoke_zeros);
    smoke_frames(60);
}
