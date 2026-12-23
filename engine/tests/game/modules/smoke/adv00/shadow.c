/* modules/adv00/shadow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/shadow.c"

#include "src/smoke/smoke.h"

TEST(shadow_draw_person_runs)
{
    smoke_boot();
    shadow_draw_person(1.0F);
    smoke_frames(60);
}
