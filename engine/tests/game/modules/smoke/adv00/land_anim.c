/* modules/adv00/land_anim.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/land_anim.c"

#include "src/smoke/smoke.h"

TEST(land_anim_start_runs)
{
    smoke_boot();
    land_anim_start(0);
    smoke_frames(60);
}
