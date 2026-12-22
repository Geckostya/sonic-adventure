/* modules/al_race/lamps.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/lamps.c"

#include "src/smoke/smoke.h"

TEST(hall_lamps_create_runs)
{
    smoke_boot();
    hall_lamps_create();
    smoke_frames(60);
}

TEST(course_lamps_create_runs)
{
    smoke_boot();
    course_lamps_create();
    smoke_frames(60);
}
