/* modules/adv00/kart_door.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "adv00/kart_door.c"

#include "src/smoke/smoke.h"

TEST(kart_door_init_runs)
{
    smoke_run(kart_door_init, 60);
}
