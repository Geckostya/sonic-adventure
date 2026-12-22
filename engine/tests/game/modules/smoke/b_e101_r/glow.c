/* modules/b_e101_r/glow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_e101_r/glow.c"

#include "src/smoke/smoke.h"

TEST(e101_mk2_glow_init_runs)
{
    smoke_boot();
    e101_mk2_glow_init();
    smoke_frames(60);
}

TEST(e101_mk2_glow_clear_runs)
{
    smoke_boot();
    e101_mk2_glow_clear();
    smoke_frames(60);
}

TEST(e101_mk2_glow_show_runs)
{
    smoke_boot();
    e101_mk2_glow_show(0);
    smoke_frames(60);
}

TEST(e101_mk2_glow_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    e101_mk2_glow_step();
    smoke_frames(60);
}

TEST(e101_mk2_glow_draw_runs)
{
    smoke_boot();
    e101_mk2_glow_draw();
    smoke_frames(60);
}
