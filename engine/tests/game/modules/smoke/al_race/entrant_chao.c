/* modules/al_race/entrant_chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/entrant_chao.c"

#include "src/smoke/smoke.h"

TEST(entrant_chao_init_runs)
{
    smoke_boot();
    entrant_chao_init(smoke_placed(smoke_idle));
    smoke_frames(60);
}

TEST(entrant_chao_step_runs)
{
    fault_zeros = 1;
    smoke_run(entrant_chao_step, 60);
}

TEST(entrant_chao_destroy_runs)
{
    smoke_run(entrant_chao_destroy, 60);
}
