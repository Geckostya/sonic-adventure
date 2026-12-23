/* modules/adv0100/book.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv0100/book.c"

#include "src/smoke/smoke.h"

TEST(egg_carrier_book1_step_runs)
{
    smoke_run(egg_carrier_book1_step, 60);
}

TEST(egg_carrier_book2_step_runs)
{
    smoke_run(egg_carrier_book2_step, 60);
}

TEST(egg_carrier_book3_step_runs)
{
    smoke_run(egg_carrier_book3_step, 60);
}
