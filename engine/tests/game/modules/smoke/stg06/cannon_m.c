/* modules/stg06/cannon_m.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg06/cannon_m.c"

#include "src/smoke/smoke.h"

TEST(cannon_m_step_runs)
{
    smoke_run(cannon_m_step, 60);
}
