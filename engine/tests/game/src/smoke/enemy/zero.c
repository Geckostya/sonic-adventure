/* src/enemy/zero.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/zero.c"
#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(zero_blind_runs)
{
    smoke_boot();
    zero_blind();
    smoke_frames(60);
}

TEST(zero_push_runs)
{
    smoke_boot();
    zero_push((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(zero_create_runs)
{
    smoke_boot();
    zero_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(zero_event_grab_runs)
{
    smoke_boot();
    zero_event_grab((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(zero_show_hatena_runs)
{
    smoke_boot();
    zero_show_hatena((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(zero_show_hirame_runs)
{
    smoke_boot();
    zero_show_hirame((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(zero_event_init_runs)
{
    smoke_run(zero_event_init, 60);
}
