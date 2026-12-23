/* modules/al_race/bow_chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "al_race/bow_chao.c"

#include "src/smoke/smoke.h"

TEST(bow_chao_init_runs)
{
    smoke_run(bow_chao_init, 60);
}
