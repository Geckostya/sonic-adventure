/* src/chaos/chaos.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/needs_data.txt): chaos_setup,
 * chaos_face_off, chaos_puddle_deform, chaos_create_child,
 * chaos_animate_surface */
#include "check.h"

#include "chaos/chaos.c"

#include "src/smoke/smoke.h"

TEST(chaos_list_nodes_runs)
{
    smoke_boot();
    chaos_list_nodes((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_draw_axes_runs)
{
    smoke_boot();
    chaos_draw_axes(1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_track_points_runs)
{
    smoke_boot();
    chaos_track_points(smoke_task(smoke_idle)->work, (void *)&smoke_zeros,
                       1.0F);
    smoke_frames(60);
}

TEST(chaos_create_task_runs)
{
    smoke_boot();
    chaos_create_task(0, (void *)smoke_noop, smoke_task(smoke_idle),
                      (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_set_material_runs)
{
    smoke_boot();
    chaos_set_material((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_tether_create_runs)
{
    smoke_boot();
    chaos_tether_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(chaos_draw_begin_runs)
{
    smoke_boot();
    chaos_draw_begin();
    smoke_frames(60);
}

TEST(chaos_distance_across_runs)
{
    smoke_boot();
    chaos_distance_across((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_distance_across_squared_runs)
{
    smoke_boot();
    chaos_distance_across_squared((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}
