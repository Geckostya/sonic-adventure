/* modules/stg06/wind.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/wind.c"

#include "src/smoke/smoke.h"

TEST(sky_deck_wind_clear_runs)
{
    smoke_boot();
    sky_deck_wind_clear();
    smoke_frames(60);
}

TEST(sky_deck_wind_step_runs)
{
    smoke_run(sky_deck_wind_step, 60);
}

TEST(sky_deck_wind_gust_set_runs)
{
    smoke_run(sky_deck_wind_gust_set, 60);
}

TEST(sky_deck_wind_gust_remove_runs)
{
    smoke_run(sky_deck_wind_gust_remove, 60);
}

TEST(sky_deck_wind_strength_runs)
{
    smoke_boot();
    sky_deck_wind_strength(1.0F, 1.0F);
    smoke_frames(60);
}

TEST(sky_deck_vent_step_runs)
{
    smoke_run(sky_deck_vent_step, 60);
}

TEST(sky_deck_wind_lift_player_runs)
{
    smoke_boot();
    sky_deck_wind_lift_player();
    smoke_frames(60);
}

TEST(decal_step_runs)
{
    smoke_run(decal_step, 60);
}

TEST(signal_step_runs)
{
    smoke_run(signal_step, 60);
}
