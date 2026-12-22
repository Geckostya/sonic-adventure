/* modules/adv0130/people.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0130/people.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_inside_people_init_runs)
{
    smoke_boot();
    egg_carrier_inside_people_init();
    smoke_frames(60);
}

TEST(egg_carrier_inside_people_place_runs)
{
    smoke_boot();
    egg_carrier_inside_people_place();
    smoke_frames(60);
}

TEST(egg_carrier_inside_people_remove_runs)
{
    smoke_boot();
    egg_carrier_inside_people_remove();
    smoke_frames(60);
}
