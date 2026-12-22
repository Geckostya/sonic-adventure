/* modules/adv02/ambient_sound.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/ambient_sound.c"

#include "src/smoke/smoke.h"

TEST(mystic_ruins_ambient_sound_step_runs)
{
    smoke_run(mystic_ruins_ambient_sound_step, 60);
}
