/* modules/al_race/palm_coconut.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/palm_coconut.c"

#include "src/smoke/smoke.h"

TEST(palm_coconut_create_runs)
{
    smoke_boot();
    palm_coconut_create(0, (void *)&smoke_zeros, (void *)&smoke_zeros, smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(palm_coconut_tell_runs)
{
    smoke_boot();
    palm_coconut_tell(smoke_placed(smoke_idle), smoke_placed(smoke_idle), 0);
    smoke_frames(60);
}

TEST(palm_coconut_get_rest_runs)
{
    smoke_boot();
    palm_coconut_get_rest((void *)&smoke_zeros, 0);
    smoke_frames(60);
}
