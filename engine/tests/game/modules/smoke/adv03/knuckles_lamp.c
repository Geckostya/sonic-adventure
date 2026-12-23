/* modules/adv03/knuckles_lamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/knuckles_lamp.c"

#include "src/smoke/smoke.h"

TEST(knuckles_lamp_step_runs)
{
    smoke_run(knuckles_lamp_step, 60);
}
