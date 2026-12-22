/* src/draw/helpers.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "draw/helpers.c"

#include "src/smoke/smoke.h"

TEST(draw_object_runs)
{
    smoke_boot();
    draw_object((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(point_toward_runs)
{
    smoke_boot();
    point_toward((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F,
                 (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(spheres_overlap_runs)
{
    smoke_boot();
    spheres_overlap((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(angle_forward_distance_runs)
{
    smoke_boot();
    angle_forward_distance(0, 0);
    smoke_frames(60);
}

TEST(angle_shortest_distance_runs)
{
    smoke_boot();
    angle_shortest_distance(0, 0);
    smoke_frames(60);
}

TEST(angle_turn_toward_runs)
{
    smoke_boot();
    angle_turn_toward(0, 0, 0);
    smoke_frames(60);
}

TEST(hud_draw_time_runs)
{
    smoke_boot();
    hud_draw_time((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(draw_line_facing_runs)
{
    smoke_boot();
    draw_line_facing((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
