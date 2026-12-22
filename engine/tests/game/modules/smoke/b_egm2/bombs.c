/* modules/b_egm2/bombs.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "b_egm2/bombs.c"

#include "src/smoke/smoke.h"

TEST(egg_walker_bombs_runs)
{
    smoke_run(egg_walker_bombs, 60);
}

TEST(egg_walker_bomb_create_runs)
{
    smoke_boot();
    egg_walker_bomb_create((void *)&smoke_zeros, (void *)&smoke_zeros, 0);
    smoke_frames(60);
}
