/* modules/stg09/card_sign.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/card_sign.c"

#include "src/smoke/smoke.h"

TEST(card_sign_step_runs)
{
    fault_zeros = 1;
    smoke_run(card_sign_step, 60);
}
