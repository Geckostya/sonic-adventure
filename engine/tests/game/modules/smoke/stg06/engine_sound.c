/* modules/stg06/engine_sound.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/engine_sound.c"

#include "src/smoke/smoke.h"

TEST(engine_sound_step_runs)
{
    smoke_run(engine_sound_step, 60);
}
