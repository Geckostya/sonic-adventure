/* modules/al_main/physics.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/physics.c"

#include "src/smoke/smoke.h"

TEST(alife_terrain_init_runs)
{
    smoke_boot();
    alife_terrain_init(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_find_sides_runs)
{
    smoke_boot();
    alife_find_sides((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_collide_terrain_runs)
{
    smoke_boot();
    alife_collide_terrain(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_set_target_runs)
{
    smoke_boot();
    alife_set_target(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_set_home_runs)
{
    smoke_boot();
    alife_set_home(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_save_pos_runs)
{
    smoke_boot();
    alife_save_pos(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_restore_pos_runs)
{
    smoke_boot();
    alife_restore_pos(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_target_distance_runs)
{
    smoke_boot();
    alife_target_distance(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_target_distance2_runs)
{
    smoke_boot();
    alife_target_distance2(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_turn_to_target_runs)
{
    smoke_boot();
    alife_turn_to_target(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_camera_distance_squared_runs)
{
    smoke_boot();
    alife_camera_distance_squared((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_apply_speed_runs)
{
    smoke_boot();
    alife_apply_speed(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_drag_runs)
{
    smoke_boot();
    alife_drag(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(alife_get_garden_runs)
{
    smoke_boot();
    alife_get_garden();
    smoke_frames(60);
}
