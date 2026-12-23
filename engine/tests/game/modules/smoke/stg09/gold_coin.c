/* modules/stg09/gold_coin.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/gold_coin.c"

#include "src/smoke/smoke.h"

TEST(gold_coin_step_runs)
{
    smoke_run(gold_coin_step, 60);
}
