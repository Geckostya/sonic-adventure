/* src/object/common.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "object/common.c"

#define SMOKE_OWN_ADD_WORLD
#include "src/smoke/smoke.h"

TEST(npc_choose_runs)
{
    smoke_boot();
    npc_choose(0);
    smoke_frames(60);
}

TEST(npc_start_runs)
{
    smoke_boot();
    npc_start(0, smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(menu_get_story_runs)
{
    smoke_boot();
    menu_get_story(0);
    smoke_frames(60);
}

TEST(npc_leave_runs)
{
    smoke_boot();
    npc_leave();
    smoke_frames(60);
}

TEST(npc_return_runs)
{
    smoke_boot();
    npc_return();
    smoke_frames(60);
}

TEST(npc_disable_runs)
{
    smoke_boot();
    npc_disable();
    smoke_frames(60);
}

TEST(npc_enable_runs)
{
    smoke_boot();
    npc_enable();
    smoke_frames(60);
}

TEST(battle_begin_runs)
{
    smoke_boot();
    battle_begin((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(battle_create_rival_runs)
{
    smoke_boot();
    battle_create_rival((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(battle_remove_rival_runs)
{
    smoke_boot();
    battle_remove_rival((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(battle_set_outcome_runs)
{
    smoke_boot();
    battle_set_outcome(0);
    smoke_frames(60);
}

TEST(title_card_load_runs)
{
    smoke_boot();
    title_card_load(1);
    smoke_frames(60);
}

TEST(title_card_draw_runs)
{
    smoke_boot();
    title_card_draw(0);
    smoke_frames(60);
}

TEST(boot_finish_runs)
{
    smoke_boot();
    boot_finish();
    smoke_frames(60);
}

TEST(menu_get_mode_runs)
{
    smoke_boot();
    menu_get_mode();
    smoke_frames(60);
}

TEST(menu_get_save_runs)
{
    smoke_boot();
    menu_get_save();
    smoke_frames(60);
}

TEST(carry_set_kind_runs)
{
    smoke_boot();
    carry_set_kind(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(carry_step_small_runs)
{
    smoke_run(carry_step_small, 60);
}

TEST(carry_step_large_runs)
{
    smoke_run(carry_step_large, 60);
}

TEST(carry_step_still_runs)
{
    smoke_run(carry_step_still, 60);
}

TEST(object_clear_touch_runs)
{
    smoke_boot();
    object_clear_touch(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_turn_back_runs)
{
    smoke_boot();
    object_turn_back(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_turn_runs)
{
    smoke_boot();
    object_turn(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(object_init_runs)
{
    smoke_boot();
    object_init();
    smoke_frames(60);
}

TEST(model_start_runs)
{
    smoke_boot();
    model_start(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(model_start_scaled_runs)
{
    smoke_boot();
    model_start_scaled(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(model_start_solid_runs)
{
    smoke_boot();
    model_start_solid(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(model_start_solid_scaled_runs)
{
    smoke_boot();
    model_start_solid_scaled(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(model_start_world_runs)
{
    fault_zeros = 1;
    smoke_boot();
    model_start_world(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(model_start_action_runs)
{
    fault_zeros = 1;
    smoke_boot();
    model_start_action(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(object_scale_shapes_runs)
{
    smoke_boot();
    object_scale_shapes(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}

TEST(object_add_world_runs)
{
    smoke_boot();
    object_add_world((void *)&smoke_zeros, smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}
