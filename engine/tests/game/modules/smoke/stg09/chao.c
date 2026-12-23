/* modules/stg09/chao.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/chao.c"

#include "src/smoke/smoke.h"

TEST(casino_chao_egg_step_runs)
{
    smoke_run(casino_chao_egg_step, 60);
}

TEST(casino_chao_clap_step_runs)
{
    smoke_run(casino_chao_clap_step, 60);
}

TEST(casino_chao_walk_step_runs)
{
    smoke_run(casino_chao_walk_step, 60);
}

TEST(casino_chao_fish_step_runs)
{
    smoke_run(casino_chao_fish_step, 60);
}

TEST(casino_chao_sleep_step_runs)
{
    smoke_run(casino_chao_sleep_step, 60);
}
