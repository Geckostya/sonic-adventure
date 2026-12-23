/* modules/al_race/door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/door.c"

#include "src/smoke/smoke.h"

TEST(door_create_runs)
{
    smoke_boot();
    door_create();
    smoke_frames(60);
}

TEST(door_opening_runs)
{
    smoke_boot();
    door_opening();
    smoke_frames(60);
}
