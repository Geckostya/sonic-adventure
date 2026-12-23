/* modules/b_egm1/shots.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm1/shots.c"

#include "src/smoke/smoke.h"

TEST(egg_hornet_volley_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    egg_hornet_volley_create((void *)&smoke_zeros);
    smoke_frames(60);
}
