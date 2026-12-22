/* modules/stg02/wind.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): windy_path_leaf_step */
#include "check.h"

#include "stg02/wind.c"

#include "src/smoke/smoke.h"

TEST(windy_leaf_blower_step_runs)
{
    smoke_run(windy_leaf_blower_step, 60);
}

TEST(windy_box_wind_step_runs)
{
    smoke_run(windy_box_wind_step, 60);
}

TEST(windy_column_wind_step_runs)
{
    smoke_run(windy_column_wind_step, 60);
}
