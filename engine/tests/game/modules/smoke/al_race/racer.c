/* modules/al_race/racer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/racer.c"

#include "src/smoke/smoke.h"

TEST(racer_init_runs)
{
    smoke_boot();
    racer_init((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(racer_attach_runs)
{
    smoke_boot();
    racer_attach((void *)&smoke_zeros, smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_detach_runs)
{
    smoke_boot();
    racer_detach((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_destroy_chao_runs)
{
    smoke_boot();
    racer_destroy_chao((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_has_chao_runs)
{
    smoke_boot();
    racer_has_chao((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_chao_runs)
{
    smoke_boot();
    racer_chao((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_work_runs)
{
    smoke_boot();
    racer_work((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_step_runs)
{
    smoke_boot();
    racer_step((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(racer_entry_step_runs)
{
    fault_zeros = 1;
    smoke_boot();
    racer_entry_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_spray_runs)
{
    smoke_boot();
    racer_spray((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_draw_spray_runs)
{
    smoke_boot();
    racer_draw_spray((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_is_active_runs)
{
    smoke_boot();
    racer_is_active((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_at_goal_runs)
{
    smoke_boot();
    racer_at_goal((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_at_podium_runs)
{
    smoke_boot();
    racer_at_podium((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_take_command_runs)
{
    smoke_boot();
    racer_take_command((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(racer_is_followed_runs)
{
    smoke_boot();
    racer_is_followed((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_clear_effect_runs)
{
    smoke_boot();
    racer_clear_effect((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_print_motion_runs)
{
    smoke_boot();
    racer_print_motion((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(racer_print_record_runs)
{
    smoke_boot();
    racer_print_record((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(racer_place_runs)
{
    smoke_boot();
    racer_place((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_face_target_runs)
{
    fault_zeros = 1;
    smoke_boot();
    racer_face_target((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_hold_path_runs)
{
    smoke_boot();
    racer_hold_path((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_path_index_runs)
{
    smoke_boot();
    racer_path_index((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_set_behavior_runs)
{
    smoke_boot();
    racer_set_behavior((void *)&smoke_zeros, (void *)smoke_noop, 0);
    smoke_frames(60);
}

TEST(racer_override_behavior_runs)
{
    smoke_boot();
    racer_override_behavior((void *)&smoke_zeros, (void *)smoke_noop);
    smoke_frames(60);
}

TEST(racer_clear_behavior_runs)
{
    smoke_boot();
    racer_clear_behavior((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_go_to_runs)
{
    fault_zeros = 1;
    smoke_boot();
    racer_go_to((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F, 0);
    smoke_frames(60);
}

TEST(racer_tell_runs)
{
    smoke_boot();
    racer_tell((void *)&smoke_zeros, 0, smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(racer_cancel_item_runs)
{
    smoke_boot();
    racer_cancel_item((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(racer_item_behavior_runs)
{
    smoke_boot();
    racer_item_behavior((void *)&smoke_zeros);
    smoke_frames(60);
}
