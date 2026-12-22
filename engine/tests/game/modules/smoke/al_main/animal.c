/* modules/al_main/animal.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_main/animal.c"

#include "src/smoke/smoke.h"

TEST(alife_animal_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    alife_animal_create((void *)&smoke_zeros, (void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}
