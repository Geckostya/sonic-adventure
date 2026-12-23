/* modules/al_race/game.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/game.c"

#include "src/smoke/smoke.h"

TEST(race_get_kind_runs)
{
    smoke_boot();
    race_get_kind((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_get_followed_lane_runs)
{
    smoke_boot();
    race_get_followed_lane((void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(fun_0cb8b510_runs)
{
    smoke_boot();
    fun_0cb8b510((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(fun_0cb8b566_runs)
{
    smoke_boot();
    fun_0cb8b566();
    smoke_frames(60);
}

TEST(race_get_entry_kind_runs)
{
    smoke_boot();
    race_get_entry_kind((void *)&smoke_zeros, 0);
    smoke_frames(60);
}

TEST(race_open_race_window_runs)
{
    smoke_boot();
    race_open_race_window();
    smoke_frames(60);
}

TEST(race_open_cups_window_runs)
{
    smoke_boot();
    race_open_cups_window();
    smoke_frames(60);
}

TEST(race_open_garden_window_runs)
{
    smoke_boot();
    race_open_garden_window();
    smoke_frames(60);
}

TEST(race_open_chao_window_runs)
{
    smoke_boot();
    race_open_chao_window();
    smoke_frames(60);
}

TEST(fun_0cb8b7ea_runs)
{
    smoke_boot();
    fun_0cb8b7ea();
    smoke_frames(60);
}

TEST(race_racer_at_place_runs)
{
    smoke_boot();
    race_racer_at_place(0);
    smoke_frames(60);
}

TEST(fun_0cb8b860_runs)
{
    smoke_boot();
    fun_0cb8b860(0, 0);
    smoke_frames(60);
}

TEST(race_request_voice_runs)
{
    smoke_boot();
    race_request_voice(0, 0);
    smoke_frames(60);
}

TEST(race_cracker_kind_runs)
{
    smoke_boot();
    race_cracker_kind();
    smoke_frames(60);
}

TEST(race_print_bits8_runs)
{
    smoke_boot();
    race_print_bits8((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(race_print_bits16_runs)
{
    smoke_boot();
    race_print_bits16((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}

TEST(race_print_bits32_runs)
{
    smoke_boot();
    race_print_bits32((void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}
