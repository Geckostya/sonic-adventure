/* src/chaos/chaos.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "chaos/chaos.c"

#include "src/smoke/smoke.h"

TEST(chaos_list_nodes_runs)
{
    smoke_boot();
    chaos_list_nodes((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_setup_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_setup(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(chaos_face_off_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_face_off(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(chaos_puddle_deform_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_puddle_deform(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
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
    fault_zeros = 1;
    smoke_boot();
    ((struct boss_mark *)&smoke_zeros)[2].node = -1;
    chaos_track_points(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(chaos_create_task_runs)
{
    smoke_boot();
    chaos_create_task(0, (void *)smoke_noop, smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_create_child_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_create_child(0, (void *)smoke_noop, smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(chaos_animate_surface_runs)
{
    fault_zeros = 1;
    smoke_boot();
    chaos_animate_surface((void *)&smoke_zeros);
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
