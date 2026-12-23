/* modules/al_main/hurt.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/hurt.c"

#include "src/smoke/smoke.h"

TEST(alife_take_hit_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_take_hit(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_hurt_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_hurt(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
