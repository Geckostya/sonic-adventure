/* modules/al_race/spray.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/spray.c"

#include "src/smoke/smoke.h"

TEST(spray_init_runs)
{
    smoke_boot();
    spray_init((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)smoke_noop, 0);
    smoke_frames(60);
}

TEST(spray_step_runs)
{
    smoke_boot();
    spray_step((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(spray_draw_runs)
{
    smoke_boot();
    spray_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(spray_set_move_runs)
{
    smoke_boot();
    spray_set_move((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(spray_set_flags_runs)
{
    smoke_boot();
    spray_set_flags((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(spray_fall_runs)
{
    smoke_boot();
    spray_fall((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(spray_init_splash_runs)
{
    smoke_boot();
    spray_init_splash((void *)&smoke_zeros);
    smoke_frames(60);
}
