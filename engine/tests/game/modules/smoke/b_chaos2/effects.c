/* modules/b_chaos2/effects.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_chaos2/effects.c"

#include "src/smoke/smoke.h"

TEST(chaos2_flash_step_runs)
{
    smoke_run(chaos2_flash_step, 60);
}

TEST(chaos2_ball_sprite_draw_runs)
{
    smoke_boot();
    chaos2_ball_sprite_draw(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(chaos2_land_fade_step_runs)
{
    fault_zeros = 1;
    smoke_run(chaos2_land_fade_step, 60);
}
