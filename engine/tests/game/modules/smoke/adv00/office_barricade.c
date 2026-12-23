/* modules/adv00/office_barricade.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/office_barricade.c"

#include "src/smoke/smoke.h"

TEST(office_barricade_init_runs)
{
    smoke_run(office_barricade_init, 60);
}
