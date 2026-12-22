/* modules/adv02/item_stand.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/item_stand.c"

#include "src/smoke/smoke.h"

TEST(item_stand_step_runs)
{
    smoke_run(item_stand_step, 60);
}
