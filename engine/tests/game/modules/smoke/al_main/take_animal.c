/* modules/al_main/take_animal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/take_animal.c"

#include "src/smoke/smoke.h"

TEST(alife_try_take_animal_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_try_take_animal(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(alife_take_animal_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_take_animal(smoke_placed(smoke_idle)->work, (void *)&smoke_zeros);
    smoke_frames(60);
}
