/* src/debug/debug.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "debug/debug.c"

#include "src/smoke/smoke.h"

TEST(debug_set_flag_runs)
{
    smoke_boot();
    debug_set_flag(0);
    smoke_frames(60);
}

TEST(debug_draw_axes_runs)
{
    smoke_boot();
    debug_draw_axes(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(debug_draw_line_runs)
{
    smoke_boot();
    debug_draw_line((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

#ifndef SA_US
TEST(debug_name_frame_runs)
{
    smoke_boot();
    debug_name_frame();
    smoke_frames(60);
}
#endif

TEST(fun_8c035f18_runs)
{
    smoke_boot();
    fun_8c035f18();
    smoke_frames(60);
}

TEST(debug_print_stage_name_runs)
{
    smoke_boot();
    debug_print_stage_name(0, 0);
    smoke_frames(60);
}
