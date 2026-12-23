/* modules/adv00/kart_pass.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/kart_pass.c"

#include "src/smoke/smoke.h"

TEST(kart_pass_init_runs)
{
    smoke_run(kart_pass_init, 60);
}
