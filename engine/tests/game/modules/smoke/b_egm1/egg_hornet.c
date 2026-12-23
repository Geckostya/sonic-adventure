/* modules/b_egm1/egg_hornet.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/egg_hornet.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_voice_runs)
{
    smoke_boot();
    egg_hornet_voice(0);
    smoke_frames(60);
}

TEST(egg_hornet_place_runs)
{
    smoke_run(egg_hornet_place, 60);
}

TEST(egg_hornet_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_create();
    smoke_frames(60);
}
