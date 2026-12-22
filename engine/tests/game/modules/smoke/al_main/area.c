/* modules/al_main/area.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/area.c"

#include "src/smoke/smoke.h"

TEST(garden_ground_init_runs)
{
    smoke_run(garden_ground_init, 60);
}

TEST(garden_water_init_runs)
{
    smoke_run(garden_water_init, 60);
}

TEST(garden_road_init_runs)
{
    smoke_run(garden_road_init, 60);
}

TEST(garden_fly_init_runs)
{
    smoke_run(garden_fly_init, 60);
}

TEST(garden_cliff_init_runs)
{
    smoke_run(garden_cliff_init, 60);
}
