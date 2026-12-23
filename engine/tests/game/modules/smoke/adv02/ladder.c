/* modules/adv02/ladder.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv02/ladder.c"

#include "src/smoke/smoke.h"

TEST(ladder_start_runs)
{
    smoke_run(ladder_start, 60);
}
