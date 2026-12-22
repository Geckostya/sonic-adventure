/* modules/adv00/mannequin.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/mannequin.c"

#include "src/smoke/smoke.h"

TEST(mannequin_step_runs)
{
    smoke_run(mannequin_step, 60);
}
