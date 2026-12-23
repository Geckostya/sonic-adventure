/* modules/adv00/kart_changer.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/kart_changer.c"

#include "src/smoke/smoke.h"

TEST(kart_changer_init_runs)
{
    smoke_run(kart_changer_init, 60);
}
