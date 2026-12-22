/* modules/stg04/billboard.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg04/billboard.c"

#include "src/smoke/smoke.h"

TEST(billboard_step_runs)
{
    smoke_run(billboard_step, 60);
}
