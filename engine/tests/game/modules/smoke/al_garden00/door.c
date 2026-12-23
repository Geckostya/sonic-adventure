/* modules/al_garden00/door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_garden00/door.c"

#include "src/smoke/smoke.h"

TEST(garden_door_init_runs)
{
    fault_zeros = 1;
    smoke_run(garden_door_init, 60);
}

TEST(garden_flags_clear_runs)
{
    fault_zeros = 1;
    smoke_boot();
    garden_flags_clear();
    smoke_frames(60);
}

TEST(garden_flags_load_runs)
{
    fault_zeros = 1;
    smoke_boot();
    garden_flags_load();
    smoke_frames(60);
}

TEST(garden_flags_save_runs)
{
    fault_zeros = 1;
    smoke_boot();
    garden_flags_save();
    smoke_frames(60);
}
