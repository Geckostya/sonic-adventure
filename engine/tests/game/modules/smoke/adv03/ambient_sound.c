/* modules/adv03/ambient_sound.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/ambient_sound.c"

#include "src/smoke/smoke.h"

TEST(ambient_sound_step_runs)
{
    smoke_run(ambient_sound_step, 60);
}
