/* modules/stg09/cards.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/cards.c"

#include "src/smoke/smoke.h"

TEST(card_display_step_runs)
{
    smoke_run(card_display_step, 60);
}

TEST(card_step_runs)
{
    smoke_run(card_step, 60);
}
