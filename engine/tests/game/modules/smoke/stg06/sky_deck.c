/* modules/stg06/sky_deck.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/sky_deck.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_step_runs)
{
    smoke_run(sky_deck_step, 60);
}

TEST(sky_deck_welcome_runs)
{
    smoke_boot();
    sky_deck_welcome();
    smoke_frames(60);
}

TEST(sky_deck_sky_step_runs)
{
    fault_zeros = 1;
    smoke_run(sky_deck_sky_step, 60);
}

TEST(sky_deck_model_draw_runs)
{
    smoke_run(sky_deck_model_draw, 60);
}

TEST(sky_deck_shadow_draw_runs)
{
    smoke_boot();
    sky_deck_shadow_draw(smoke_placed(smoke_idle), (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(sky_deck_model_world_runs)
{
    fault_zeros = 1;
    smoke_run(sky_deck_model_world, 60);
}

TEST(sky_deck_model_destroy_runs)
{
    smoke_run(sky_deck_model_destroy, 60);
}

TEST(edge_0_step_runs)
{
    fault_zeros = 1;
    smoke_run(edge_0_step, 60);
}

TEST(branch_l_step_runs)
{
    fault_zeros = 1;
    smoke_run(branch_l_step, 60);
}

TEST(branch_s_step_runs)
{
    fault_zeros = 1;
    smoke_run(branch_s_step, 60);
}

TEST(pole_s_step_runs)
{
    fault_zeros = 1;
    smoke_run(pole_s_step, 60);
}

TEST(pole_l_step_runs)
{
    fault_zeros = 1;
    smoke_run(pole_l_step, 60);
}

TEST(base_l_step_runs)
{
    fault_zeros = 1;
    smoke_run(base_l_step, 60);
}

TEST(rest_6_step_runs)
{
    fault_zeros = 1;
    smoke_run(rest_6_step, 60);
}

TEST(rest_45_step_runs)
{
    fault_zeros = 1;
    smoke_run(rest_45_step, 60);
}

TEST(block_0_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_0_step, 60);
}

TEST(block_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_1_step, 60);
}

TEST(block_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_2_step, 60);
}

TEST(block_3_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_3_step, 60);
}

TEST(block_4_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_4_step, 60);
}

TEST(block_5_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_5_step, 60);
}

TEST(cover_step_runs)
{
    fault_zeros = 1;
    smoke_run(cover_step, 60);
}

TEST(screw_step_runs)
{
    fault_zeros = 1;
    smoke_run(screw_step, 60);
}

TEST(launcher_step_runs)
{
    fault_zeros = 1;
    smoke_run(launcher_step, 60);
}

TEST(block_6_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_6_step, 60);
}

TEST(block_7_step_runs)
{
    fault_zeros = 1;
    smoke_run(block_7_step, 60);
}

TEST(rail_l_step_runs)
{
    fault_zeros = 1;
    smoke_run(rail_l_step, 60);
}

TEST(rail_s_step_runs)
{
    fault_zeros = 1;
    smoke_run(rail_s_step, 60);
}

TEST(fun_0c90226c_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c90226c, 60);
}

TEST(lantern_step_runs)
{
    fault_zeros = 1;
    smoke_run(lantern_step, 60);
}

TEST(tower_i_step_runs)
{
    fault_zeros = 1;
    smoke_run(tower_i_step, 60);
}

TEST(rest_9_step_runs)
{
    fault_zeros = 1;
    smoke_run(rest_9_step, 60);
}

TEST(fun_0c902284_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c902284, 60);
}

TEST(cold_fan_step_runs)
{
    fault_zeros = 1;
    smoke_run(cold_fan_step, 60);
}

TEST(fun_0c902290_runs)
{
    smoke_run(fun_0c902290, 60);
}

TEST(fun_0c902296_runs)
{
    smoke_run(fun_0c902296, 60);
}

TEST(fun_0c90229c_runs)
{
    smoke_run(fun_0c90229c, 60);
}

TEST(fun_0c9022a2_runs)
{
    smoke_run(fun_0c9022a2, 60);
}

TEST(fun_0c9022a8_runs)
{
    smoke_run(fun_0c9022a8, 60);
}

TEST(fun_0c9022ae_runs)
{
    smoke_run(fun_0c9022ae, 60);
}

TEST(fun_0c9022b4_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c9022b4, 60);
}

TEST(carrier_step_runs)
{
    smoke_run(carrier_step, 60);
}

TEST(carrier2_step_runs)
{
    smoke_run(carrier2_step, 60);
}

TEST(carrier3_step_runs)
{
    smoke_run(carrier3_step, 60);
}

TEST(fun_0c9022cc_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c9022cc, 60);
}

TEST(fun_0c9022d2_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c9022d2, 60);
}

TEST(fun_0c9022d8_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c9022d8, 60);
}

TEST(fun_0c9022de_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c9022de, 60);
}

TEST(fun_0c9022e4_runs)
{
    fault_zeros = 1;
    smoke_run(fun_0c9022e4, 60);
}

TEST(ctrltower_step_runs)
{
    fault_zeros = 1;
    smoke_run(ctrltower_step, 60);
}

TEST(scope_step_runs)
{
    smoke_run(scope_step, 60);
}

TEST(edge_step_runs)
{
    fault_zeros = 1;
    smoke_run(edge_step, 60);
}

TEST(la_step_runs)
{
    smoke_run(la_step, 60);
}

TEST(lb_step_runs)
{
    smoke_run(lb_step, 60);
}

TEST(lc_step_runs)
{
    fault_zeros = 1;
    smoke_run(lc_step, 60);
}

TEST(stop_step_runs)
{
    fault_zeros = 1;
    smoke_run(stop_step, 60);
}

TEST(s_wing_step_runs)
{
    smoke_run(s_wing_step, 60);
}

TEST(s_map_step_runs)
{
    smoke_run(s_map_step, 60);
}

TEST(s_obj_step_runs)
{
    smoke_run(s_obj_step, 60);
}

TEST(s_eng_step_runs)
{
    smoke_run(s_eng_step, 60);
}

TEST(sky_deck_try_leave_runs)
{
    smoke_boot();
    sky_deck_try_leave(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(next_act_step_runs)
{
    smoke_run(next_act_step, 60);
}

TEST(sky_deck_voice_change_act_step_runs)
{
    smoke_run(sky_deck_voice_change_act_step, 60);
}

TEST(sky_deck_change_act_step_runs)
{
    smoke_run(sky_deck_change_act_step, 60);
}

TEST(sky_deck_grip_start_runs)
{
    smoke_run(sky_deck_grip_start, 60);
}

TEST(hangpole_start_runs)
{
    smoke_run(hangpole_start, 60);
}

TEST(cyl_s_start_runs)
{
    fault_zeros = 1;
    smoke_run(cyl_s_start, 60);
}

TEST(tank_h_start_runs)
{
    fault_zeros = 1;
    smoke_run(tank_h_start, 60);
}

TEST(top_0_start_runs)
{
    smoke_run(top_0_start, 60);
}

TEST(radder_start_runs)
{
    smoke_run(radder_start, 60);
}

TEST(duct_start_runs)
{
    smoke_run(duct_start, 60);
}

TEST(untei_start_runs)
{
    smoke_run(untei_start, 60);
}

TEST(fence_l_start_runs)
{
    smoke_run(fence_l_start, 60);
}

TEST(fence_m_start_runs)
{
    smoke_run(fence_m_start, 60);
}

TEST(fence_s_start_runs)
{
    smoke_run(fence_s_start, 60);
}

TEST(hang_a_start_runs)
{
    smoke_run(hang_a_start, 60);
}

TEST(hang_b_start_runs)
{
    smoke_run(hang_b_start, 60);
}

TEST(hang_c_start_runs)
{
    smoke_run(hang_c_start, 60);
}

TEST(trails_reset_runs)
{
    smoke_boot();
    trails_reset();
    smoke_frames(60);
}

TEST(trail_start_runs)
{
    smoke_run(trail_start, 60);
}

TEST(trail_step_runs)
{
    smoke_run(trail_step, 60);
}

TEST(trail_camera_step_runs)
{
    smoke_run(trail_camera_step, 60);
}

TEST(trails_move_runs)
{
    smoke_boot();
    trails_move();
    smoke_frames(60);
}

TEST(trails_draw_runs)
{
    smoke_boot();
    trails_draw();
    smoke_frames(60);
}

TEST(t_colli_start_runs)
{
    smoke_run(t_colli_start, 60);
}

TEST(t_colli_step_runs)
{
    smoke_run(t_colli_step, 60);
}

TEST(t_colli_draw_runs)
{
    smoke_run(t_colli_draw, 60);
}

TEST(t_colli_destroy_runs)
{
    smoke_run(t_colli_destroy, 60);
}

TEST(trail_volume_set_runs)
{
    smoke_boot();
    trail_volume_set(smoke_placed(smoke_idle)->work, 0, 0, 1.0F, 1.0F, 1.0F, 1.0F, 1.0F);
    smoke_frames(60);
}

TEST(scroll_draw_runs)
{
    fault_zeros = 1;
    smoke_run(scroll_draw, 60);
}

TEST(trail_destroy_runs)
{
    smoke_run(trail_destroy, 60);
}

TEST(sky_deck_floor_move_runs)
{
    smoke_boot();
    sky_deck_floor_move((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}

TEST(flap01_start_runs)
{
    fault_zeros = 1;
    smoke_run(flap01_start, 60);
}

TEST(flap02_start_runs)
{
    fault_zeros = 1;
    smoke_run(flap02_start, 60);
}

TEST(flap_step_runs)
{
    fault_zeros = 1;
    smoke_run(flap_step, 60);
}

TEST(w_wall_step_runs)
{
    smoke_run(w_wall_step, 60);
}

TEST(draft_reset_runs)
{
    smoke_boot();
    draft_reset();
    smoke_frames(60);
}

TEST(draft_step_runs)
{
    smoke_boot();
    draft_step(0);
    smoke_frames(60);
}

TEST(homing_start_runs)
{
    smoke_run(homing_start, 60);
}

TEST(homing_step_runs)
{
    fault_zeros = 1;
    smoke_run(homing_step, 60);
}

TEST(homing_destroy_runs)
{
    smoke_run(homing_destroy, 60);
}
