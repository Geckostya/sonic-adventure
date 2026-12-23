/* modules/stg07/burning_bow.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg07/burning_bow.c"

#include "src/smoke/smoke.h"

TEST(burning_bow_step_runs)
{
    smoke_run(burning_bow_step, 60);
}
