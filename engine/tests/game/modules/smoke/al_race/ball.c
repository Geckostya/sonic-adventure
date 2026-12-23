/* modules/al_race/ball.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/ball.c"

#include "src/smoke/smoke.h"

TEST(ball_create_runs)
{
    smoke_boot();
    ball_create();
    smoke_frames(60);
}

TEST(ball_tell_runs)
{
    smoke_boot();
    ball_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(ball_get_place_runs)
{
    smoke_boot();
    ball_get_place((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
