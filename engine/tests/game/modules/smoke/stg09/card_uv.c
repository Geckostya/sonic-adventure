/* modules/stg09/card_uv.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/card_uv.c"

#include "src/smoke/smoke.h"

TEST(card_uv_step_runs)
{
    smoke_run(card_uv_step, 60);
}
