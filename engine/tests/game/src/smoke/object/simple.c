/* src/object/simple.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): object_collision_init */
#include "check.h"

#include "object/simple.c"

#include "src/smoke/smoke.h"

TEST(object_draw_tree_scaled_runs)
{
    smoke_boot();
    object_draw_tree_scaled((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, 1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_draw_tree_runs)
{
    smoke_boot();
    object_draw_tree((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_world_copy_runs)
{
    smoke_boot();
    object_world_copy((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_world_place_runs)
{
    smoke_boot();
    object_world_place((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, 1.0F);
    smoke_frames(60);
}

TEST(object_force_clear_runs)
{
    smoke_boot();
    object_force_clear((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_world_add_sized_runs)
{
    fault_zeros = 1;
    smoke_boot();
    object_world_add_sized(smoke_placed(smoke_idle), (void *)&smoke_zeros, 0, 1.0F);
    smoke_frames(60);
}

TEST(object_world_test_radius_runs)
{
    smoke_boot();
    object_world_test_radius(smoke_placed(smoke_idle)->work, 1.0F);
    smoke_frames(60);
}

TEST(object_draw_tree_zyx_runs)
{
    smoke_boot();
    object_draw_tree_zyx((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, 1.0F, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_world_free_runs)
{
    smoke_boot();
    object_world_free(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_bounce_runs)
{
    smoke_boot();
    object_bounce((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(meshset_count_points_runs)
{
    smoke_boot();
    meshset_count_points((void *)&smoke_zeros);
    smoke_frames(60);
}
