/* modules/adv02/people.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/people.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_people_place_runs)
{
    smoke_boot();
    mystic_ruins_people_place();
    smoke_frames(60);
}

TEST(mystic_ruins_people_remove_runs)
{
    smoke_boot();
    mystic_ruins_people_remove();
    smoke_frames(60);
}
