/* modules/stg10/lamp.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg10/lamp.c"

#include "src/smoke/smoke.h"

TEST(pin_lamp_step_runs)
{
    smoke_run(pin_lamp_step, 60);
}

TEST(side_lamp_step_runs)
{
    smoke_run(side_lamp_step, 60);
}
