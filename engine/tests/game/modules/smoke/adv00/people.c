/* modules/adv00/people.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/people.c"

#include "src/smoke/smoke.h"

TEST(station_square_people_place_runs)
{
    smoke_boot();
    station_square_people_place();
    smoke_frames(60);
}

TEST(station_square_people_remove_runs)
{
    smoke_boot();
    station_square_people_remove();
    smoke_frames(60);
}
