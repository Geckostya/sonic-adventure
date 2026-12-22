/* modules/stg09/helpers.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/helpers.c"

#include "src/smoke/smoke.h"

TEST(casino_any_below_runs)
{
    smoke_boot();
    casino_any_below(1.0F);
    smoke_frames(60);
}

TEST(casino_any_above_runs)
{
    smoke_boot();
    casino_any_above(1.0F);
    smoke_frames(60);
}

TEST(casino_any_in_cylinder_runs)
{
    smoke_boot();
    casino_any_in_cylinder((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(casino_world_add_runs)
{
    smoke_boot();
    casino_world_add(smoke_placed(smoke_idle), (void *)&smoke_zeros, 1.0F, 0);
    smoke_frames(60);
}

TEST(casino_world_remove_runs)
{
    smoke_run(casino_world_remove, 60);
}

TEST(casino_world_set_model_runs)
{
    smoke_boot();
    casino_world_set_model(smoke_placed(smoke_idle), (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(casino_world_test_near_runs)
{
    smoke_boot();
    casino_world_test_near(smoke_placed(smoke_idle), 1.0F);
    smoke_frames(60);
}

TEST(casino_turn_to_runs)
{
    smoke_boot();
    casino_turn_to(smoke_placed(smoke_idle), (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(casino_carry_turn_runs)
{
    smoke_boot();
    casino_carry_turn(smoke_placed(smoke_idle), (void *)&smoke_zeros, 0, 1.0F);
    smoke_frames(60);
}

TEST(casino_draw_sphere_runs)
{
    smoke_boot();
    casino_draw_sphere((void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(casino_draw_cylinder_runs)
{
    smoke_boot();
    casino_draw_cylinder((void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(model_prop_start_runs)
{
    smoke_boot();
    model_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_shift_make_runs)
{
    fault_zeros = 1;
    smoke_boot();
    uv_shift_make((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_shift_use_runs)
{
    fault_zeros = 1;
    smoke_boot();
    uv_shift_use((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_shift_restore_runs)
{
    fault_zeros = 1;
    smoke_boot();
    uv_shift_restore((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_shift_free_runs)
{
    smoke_boot();
    uv_shift_free((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_scroll_save_runs)
{
    fault_zeros = 1;
    smoke_boot();
    uv_scroll_save((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_scroll_move_runs)
{
    fault_zeros = 1;
    smoke_boot();
    uv_scroll_move((void *)&smoke_zeros, 1, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(uv_scroll_restore_runs)
{
    fault_zeros = 1;
    smoke_boot();
    uv_scroll_restore((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(uv_scroll_release_runs)
{
    smoke_boot();
    uv_scroll_release((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(casino_blend_palette_runs)
{
    smoke_boot();
    casino_blend_palette((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(casino_blend_set_areas_runs)
{
    smoke_boot();
    casino_blend_set_areas(1.0F);
    smoke_frames(60);
}

TEST(texture_swap_save_runs)
{
    fault_zeros = 1;
    smoke_boot();
    texture_swap_save((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(texture_swap_use_runs)
{
    fault_zeros = 1;
    smoke_boot();
    texture_swap_use((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(texture_swap_restore_runs)
{
    fault_zeros = 1;
    smoke_boot();
    texture_swap_restore((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(texture_swap_release_runs)
{
    smoke_boot();
    texture_swap_release((void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(casino_dust_toward_camera_runs)
{
    smoke_boot();
    casino_dust_toward_camera((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(scaled_zxy_prop_start_runs)
{
    smoke_boot();
    scaled_zxy_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(scaled_prop_start_runs)
{
    smoke_boot();
    scaled_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(scaled_solid_prop_start_runs)
{
    smoke_boot();
    scaled_solid_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(ranged_scaled_solid_prop_start_runs)
{
    smoke_boot();
    ranged_scaled_solid_prop_start(smoke_placed(smoke_idle), 1.0F, (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(unlit_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    unlit_prop_start(smoke_placed(smoke_idle), 1.0F, (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(ranged_prop_start_runs)
{
    smoke_boot();
    ranged_prop_start(1.0F, smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(solid_prop_start_runs)
{
    smoke_boot();
    solid_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(world_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    world_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(motion_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    motion_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(spin_prop_start_runs)
{
    smoke_boot();
    spin_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(pushed_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    pushed_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(scroll_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    scroll_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1);
    smoke_frames(60);
}

TEST(scroll_sound_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    scroll_sound_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1, 0);
    smoke_frames(60);
}

TEST(shift_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shift_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1, 0);
    smoke_frames(60);
}

TEST(shift_world_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shift_world_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1, 0);
    smoke_frames(60);
}

TEST(shift_motion_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shift_motion_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1, 0);
    smoke_frames(60);
}

TEST(swap_solid_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    swap_solid_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1, (void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(swap_turn_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    swap_turn_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(swap_world_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    swap_world_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 0, 1);
    smoke_frames(60);
}

TEST(shift_solid_prop_start_runs)
{
    fault_zeros = 1;
    smoke_boot();
    shift_solid_prop_start(smoke_placed(smoke_idle), (void *)&smoke_zeros, (void *)&smoke_zeros, 1, (void *)&smoke_zeros, 1, 0);
    smoke_frames(60);
}
