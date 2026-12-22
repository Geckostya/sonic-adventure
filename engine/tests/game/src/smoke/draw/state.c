/* src/draw/state.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/state.c"

#include "src/smoke/smoke.h"

TEST(draw_state_save_runs)
{
    smoke_boot();
    draw_state_save();
    smoke_frames(60);
}

TEST(draw_state_restore_runs)
{
    smoke_boot();
    draw_state_restore();
    smoke_frames(60);
}

TEST(draw_constant_attr_runs)
{
    smoke_boot();
    draw_constant_attr(0, 0);
    smoke_frames(60);
}

TEST(draw_translucent_runs)
{
    smoke_boot();
    draw_translucent(1.0F);
    smoke_frames(60);
}
