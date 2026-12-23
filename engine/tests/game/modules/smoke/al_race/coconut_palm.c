/* modules/al_race/coconut_palm.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/coconut_palm.c"

#include "src/smoke/smoke.h"

TEST(coconut_palm_create_runs)
{
    smoke_boot();
    coconut_palm_create();
    smoke_frames(60);
}

TEST(coconut_palm_tell_runs)
{
    smoke_boot();
    coconut_palm_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(coconut_palm_get_place_runs)
{
    smoke_boot();
    coconut_palm_get_place((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
