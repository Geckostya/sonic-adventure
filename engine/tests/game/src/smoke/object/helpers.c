/* src/object/helpers.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/helpers.c"

#include "src/smoke/smoke.h"

TEST(vector_copy_runs)
{
    smoke_boot();
    vector_copy((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(angles_copy_runs)
{
    smoke_boot();
    angles_copy((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_clear_runs)
{
    smoke_boot();
    vector_clear((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_add_runs)
{
    smoke_boot();
    vector_add((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_sub_runs)
{
    smoke_boot();
    vector_sub((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_between_runs)
{
    smoke_boot();
    vector_between((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_step_draw_range_runs)
{
    fault_zeros = 1;
    smoke_run(object_step_draw_range, 60);
}

TEST(object_step_draw_runs)
{
    fault_zeros = 1;
    smoke_run(object_step_draw, 60);
}

TEST(object_draw_model_runs)
{
    smoke_run(object_draw_model, 60);
}

TEST(object_draw_model_scaled_runs)
{
    smoke_run(object_draw_model_scaled, 60);
}

TEST(object_draw_action_runs)
{
    fault_zeros = 1;
    smoke_run(object_draw_action, 60);
}

TEST(object_touch_moved_runs)
{
    smoke_boot();
    object_touch_moved(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_dot_runs)
{
    smoke_boot();
    vector_dot((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_cross_runs)
{
    smoke_boot();
    vector_cross((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_length_runs)
{
    smoke_boot();
    vector_length((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_aim_z_runs)
{
    smoke_boot();
    vector_aim_z((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_aim_y_runs)
{
    smoke_boot();
    vector_aim_y((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_aim_x_runs)
{
    smoke_boot();
    vector_aim_x((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_reflect_runs)
{
    smoke_boot();
    vector_reflect((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(arrow_draw_runs)
{
    smoke_boot();
    arrow_draw((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(arrow_draw_y_runs)
{
    smoke_boot();
    arrow_draw_y((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(marker_draw_runs)
{
    smoke_boot();
    marker_draw((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(item_pick_runs)
{
    smoke_boot();
    item_pick((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(item_drop_runs)
{
    smoke_boot();
    item_drop(smoke_placed(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(polygon_contains_runs)
{
    smoke_boot();
    polygon_contains((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(words_copy_runs)
{
    smoke_boot();
    words_copy((void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(player_get_middle_runs)
{
    smoke_boot();
    player_get_middle(0, 1, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mirror_clear_runs)
{
    smoke_boot();
    mirror_clear();
    smoke_frames(60);
}

TEST(mirror_count_runs)
{
    smoke_boot();
    mirror_count();
    smoke_frames(60);
}

TEST(mirror_add_runs)
{
    fault_zeros = 1;
    smoke_boot();
    mirror_add(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(mirror_draw_runs)
{
    smoke_boot();
    mirror_draw(smoke_placed(smoke_idle), (void *)smoke_noop);
    smoke_frames(60);
}

TEST(object_add_world_model_runs)
{
    smoke_boot();
    object_add_world_model(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_world_follow_runs)
{
    fault_zeros = 1;
    smoke_boot();
    object_world_follow(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_world_test_runs)
{
    fault_zeros = 1;
    smoke_boot();
    object_world_test(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(collision_shapes_on_runs)
{
    smoke_boot();
    collision_shapes_on(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(collision_shapes_off_runs)
{
    smoke_boot();
    collision_shapes_off(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(action_advance_runs)
{
    fault_zeros = 1;
    smoke_boot();
    action_advance((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(players_near_runs)
{
    fault_zeros = 1;
    smoke_boot();
    players_near((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(vector_distance2_runs)
{
    smoke_boot();
    vector_distance2((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(jump_aim_runs)
{
    smoke_boot();
    jump_aim((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(vector_cos_runs)
{
    smoke_boot();
    vector_cos((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(stage_before_bosses_runs)
{
    smoke_boot();
    stage_before_bosses();
    smoke_frames(60);
}

TEST(vector_normalize_runs)
{
    smoke_boot();
    vector_normalize((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_idle_runs)
{
    smoke_run(object_idle, 60);
}
