/* modules/advertise/screen.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "advertise/screen.c"

#include "src/smoke/smoke.h"

TEST(screen_create_runs)
{
    smoke_boot();
    screen_create((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(screen_kill_runs)
{
    smoke_boot();
    screen_kill();
    smoke_frames(60);
}

TEST(screen_go_wheel_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_go_wheel(0);
    smoke_frames(60);
}

TEST(screen_go_runs)
{
    fault_zeros = 1;
    smoke_boot();
    screen_go(0);
    smoke_frames(60);
}
