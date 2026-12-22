/* modules/adv00/employee_card.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/employee_card.c"

#include "src/smoke/smoke.h"

TEST(employee_card_init_runs)
{
    smoke_run(employee_card_init, 60);
}
