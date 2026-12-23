/* modules/b_robo/debris.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/debris.c"

#include "src/smoke/smoke.h"

TEST(erobo_debris_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_debris_create((void *)&smoke_zeros, (void *)&smoke_zeros, 1.0F);
    smoke_frames(60);
}
