/* modules/al_race/cheer_chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/cheer_chao.c"

#include "src/smoke/smoke.h"

TEST(cheer_chao_init_runs)
{
    smoke_run(cheer_chao_init, 60);
}
