/* modules/adv03/chaos_emerald.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv03/chaos_emerald.c"

#include "src/smoke/smoke.h"

TEST(past_chaos_emerald_step_runs)
{
    smoke_run(past_chaos_emerald_step, 60);
}
