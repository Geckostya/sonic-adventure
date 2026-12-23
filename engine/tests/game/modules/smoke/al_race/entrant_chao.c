/* modules/al_race/entrant_chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
/* left out, as they walk the disc's data (smoke/left_out.txt): entrant_chao_init */
#include "check.h"

#include "al_race/entrant_chao.c"

#include "src/smoke/smoke.h"

TEST(entrant_chao_step_runs)
{
    fault_zeros = 1;
    smoke_run(entrant_chao_step, 60);
}

TEST(entrant_chao_destroy_runs)
{
    smoke_run(entrant_chao_destroy, 60);
}
