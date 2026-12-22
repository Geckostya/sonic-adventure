/* src/draw/draw.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/draw.c"

#include "src/smoke/smoke.h"

TEST(draw_set_material_runs)
{
    smoke_boot();
    draw_set_material(1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(draw_line_runs)
{
    smoke_boot();
    draw_line(1.0F, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(draw_line_colored_runs)
{
    smoke_boot();
    draw_line_colored(1.0F, 1.0F, 1.0F, (void *)&smoke_zeros, 1.0F, 1.0F, 1.0F,
                      (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_line_v_runs)
{
    smoke_boot();
    draw_line_v((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(draw_highlight_near_runs)
{
    smoke_boot();
    draw_highlight_near(smoke_task(smoke_idle)->work, 0);
    smoke_frames(60);
}
