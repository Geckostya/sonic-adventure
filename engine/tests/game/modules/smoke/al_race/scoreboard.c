/* modules/al_race/scoreboard.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/scoreboard.c"

#include "src/smoke/smoke.h"

TEST(race_time_copy_runs)
{
    smoke_boot();
    race_time_copy((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_time_copy_to_runs)
{
    smoke_boot();
    race_time_copy_to((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_time_compare_runs)
{
    smoke_boot();
    race_time_compare((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_time_swap_runs)
{
    smoke_boot();
    race_time_swap((void *)&smoke_zeros, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_rival_name_by_type_runs)
{
    smoke_boot();
    race_rival_name_by_type((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(race_rival_name_by_egg_runs)
{
    smoke_boot();
    race_rival_name_by_egg((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(race_clock_clear_runs)
{
    smoke_boot();
    race_clock_clear((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_clock_set_best_runs)
{
    smoke_boot();
    race_clock_set_best((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_clock_step_runs)
{
    smoke_boot();
    race_clock_step((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_clock_draw_runs)
{
    smoke_boot();
    race_clock_draw((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(standings_init_runs)
{
    smoke_boot();
    standings_init((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(standings_update_runs)
{
    smoke_boot();
    standings_update((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(standings_lane_runs)
{
    smoke_boot();
    standings_lane((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(standings_index_of_runs)
{
    smoke_boot();
    standings_index_of((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(standings_draw_runs)
{
    smoke_boot();
    standings_draw((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(standings_draw_marker_runs)
{
    smoke_boot();
    standings_draw_marker((void *)&smoke_zeros, 0, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_records_reset_unmarked_runs)
{
    smoke_boot();
    race_records_reset_unmarked((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_records_enter_runs)
{
    smoke_boot();
    race_records_enter((void *)&smoke_zeros, (void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_records_draw_runs)
{
    smoke_boot();
    race_records_draw((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_draw_digit_runs)
{
    smoke_boot();
    race_draw_digit((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}
