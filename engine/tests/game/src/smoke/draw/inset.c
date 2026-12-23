/* src/draw/inset.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/inset.c"

#include "src/smoke/smoke.h"

TEST(inset_clip_runs)
{
    smoke_boot();
    inset_clip(0);
    smoke_frames(60);
}

TEST(inset_show_runs)
{
    smoke_boot();
    inset_show();
    smoke_frames(60);
}

TEST(inset_hide_runs)
{
    smoke_boot();
    inset_hide();
    smoke_frames(60);
}

TEST(inset_toggle_runs)
{
    smoke_boot();
    inset_toggle();
    smoke_frames(60);
}

TEST(inset_update_runs)
{
    smoke_boot();
    inset_update();
    smoke_frames(60);
}

TEST(inset_set_size_runs)
{
    smoke_boot();
    inset_set_size(0, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(inset_resize_runs)
{
    smoke_boot();
    inset_resize(0, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(inset_create_task_runs)
{
    smoke_boot();
    inset_create_task((void *)smoke_noop);
    smoke_frames(60);
}

TEST(inset_step_task_runs)
{
    smoke_boot();
    inset_step_task();
    smoke_frames(60);
}

TEST(inset_draw_runs)
{
    smoke_boot();
    inset_draw();
    smoke_frames(60);
}
