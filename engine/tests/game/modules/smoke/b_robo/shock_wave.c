/* modules/b_robo/shock_wave.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_robo/shock_wave.c"

#include "src/smoke/smoke.h"

TEST(erobo_shock_wave_create_runs)
{
    fault_zeros = 1;
    smoke_boot();
    erobo_shock_wave_create(smoke_placed(smoke_idle)->work);
    smoke_frames(60);
}
