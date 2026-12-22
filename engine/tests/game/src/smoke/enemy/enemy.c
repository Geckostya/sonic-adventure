/* src/enemy/enemy.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "enemy/enemy.c"

#include "src/smoke/smoke.h"

TEST(enemy_alloc_record_runs)
{
    smoke_boot();
    enemy_alloc_record(smoke_task(smoke_idle), smoke_task(smoke_idle)->work);
    smoke_frames(60);
}

TEST(enemy_end_runs)
{
    smoke_boot();
    enemy_end(smoke_task(smoke_idle), smoke_task(smoke_idle)->work,
              (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_sees_player_runs)
{
    smoke_boot();
    enemy_sees_player(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_collide_runs)
{
    smoke_boot();
    enemy_collide(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_set_home_runs)
{
    smoke_boot();
    enemy_set_home(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_save_pos_runs)
{
    smoke_boot();
    enemy_save_pos(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_restore_pos_runs)
{
    smoke_boot();
    enemy_restore_pos(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_target_distance_runs)
{
    smoke_boot();
    enemy_target_distance(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_target_distance2_runs)
{
    smoke_boot();
    enemy_target_distance2(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_aim_at_target_runs)
{
    smoke_boot();
    enemy_aim_at_target(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_turn_to_target_runs)
{
    smoke_boot();
    enemy_turn_to_target(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_home_distance_runs)
{
    smoke_boot();
    enemy_home_distance(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_home_distance2_runs)
{
    smoke_boot();
    enemy_home_distance2(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_aim_at_home_runs)
{
    smoke_boot();
    enemy_aim_at_home(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_turn_home_runs)
{
    smoke_boot();
    enemy_turn_home(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_player_distance2_runs)
{
    smoke_boot();
    enemy_player_distance2(smoke_task(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(enemy_aim_at_player_runs)
{
    smoke_boot();
    enemy_aim_at_player(smoke_task(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(enemy_turn_to_player_runs)
{
    smoke_boot();
    enemy_turn_to_player(smoke_task(smoke_idle)->work, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(enemy_turn_from_player_runs)
{
    smoke_boot();
    enemy_turn_from_player(smoke_task(smoke_idle)->work, (void *)&smoke_zeros,
                           0);
    smoke_frames(60);
}

TEST(enemy_on_screen_runs)
{
    smoke_boot();
    enemy_on_screen((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_target_near_player_runs)
{
    smoke_boot();
    enemy_target_near_player(smoke_task(smoke_idle)->work, (void *)&smoke_zeros,
                             0, 0);
    smoke_frames(60);
}

TEST(enemy_break_runs)
{
    smoke_boot();
    enemy_break(smoke_task(smoke_idle)->work, (void *)&smoke_zeros,
                (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_scatter_debris_runs)
{
    smoke_boot();
    enemy_scatter_debris(smoke_task(smoke_idle)->work, 0);
    smoke_frames(60);
}

TEST(enemy_spring_scale_runs)
{
    smoke_boot();
    enemy_spring_scale(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(enemy_bounce_player_runs)
{
    smoke_boot();
    enemy_bounce_player(0);
    smoke_frames(60);
}

TEST(enemy_take_hit_runs)
{
    smoke_boot();
    enemy_take_hit(smoke_task(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
