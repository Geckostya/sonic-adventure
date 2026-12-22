/* modules/shooting/furniture.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "shooting/furniture.c"

#include "src/smoke/smoke.h"

TEST(furniture_tv1_step_runs)
{
    smoke_run(furniture_tv1_step, 60);
}

TEST(furniture_isu1_step_runs)
{
    smoke_run(furniture_isu1_step, 60);
}

TEST(furniture_isu2_step_runs)
{
    smoke_run(furniture_isu2_step, 60);
}

TEST(furniture_tansu_step_runs)
{
    smoke_run(furniture_tansu_step, 60);
}

TEST(furniture_kabin_step_runs)
{
    smoke_run(furniture_kabin_step, 60);
}

TEST(furniture_kaiga_step_runs)
{
    smoke_run(furniture_kaiga_step, 60);
}

TEST(furniture_tv2_step_runs)
{
    smoke_run(furniture_tv2_step, 60);
}

TEST(furniture_reizou_step_runs)
{
    smoke_run(furniture_reizou_step, 60);
}

TEST(furniture_sofa_step_runs)
{
    smoke_run(furniture_sofa_step, 60);
}

TEST(furniture_tana_step_runs)
{
    smoke_run(furniture_tana_step, 60);
}

TEST(furniture_yakan_step_runs)
{
    smoke_run(furniture_yakan_step, 60);
}
