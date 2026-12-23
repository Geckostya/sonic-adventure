/* modules/al_race/race_rival.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/race_rival.c"

#include "src/smoke/smoke.h"

TEST(race_create_chao_runs)
{
    smoke_boot();
    race_create_chao((void *)smoke_noop, (void *)&smoke_zeros);
    smoke_frames(60);
}

TEST(race_rival_init_runs)
{
    smoke_boot();
    race_rival_init((void *)&smoke_zeros, (void *)&smoke_zeros, 0, 0);
    smoke_frames(60);
}
