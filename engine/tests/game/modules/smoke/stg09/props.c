/* modules/stg09/props.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg09/props.c"

#include "src/smoke/smoke.h"

TEST(telepot_step_runs)
{
    fault_zeros = 1;
    smoke_run(telepot_step, 60);
}

TEST(telepot_holding_runs)
{
    smoke_boot();
    telepot_holding();
    smoke_frames(60);
}

TEST(light_a_step_runs)
{
    smoke_run(light_a_step, 60);
}

TEST(light_b_step_runs)
{
    smoke_run(light_b_step, 60);
}

TEST(fk_a_step_runs)
{
    smoke_run(fk_a_step, 60);
}

TEST(fk_b_step_runs)
{
    smoke_run(fk_b_step, 60);
}

TEST(slotisu_step_runs)
{
    smoke_run(slotisu_step, 60);
}

TEST(dento_step_runs)
{
    smoke_run(dento_step, 60);
}

TEST(flower_a_step_runs)
{
    smoke_run(flower_a_step, 60);
}

TEST(flower_b_step_runs)
{
    smoke_run(flower_b_step, 60);
}

TEST(flower_al_step_runs)
{
    smoke_run(flower_al_step, 60);
}

TEST(flower_bl_step_runs)
{
    smoke_run(flower_bl_step, 60);
}

TEST(saku_step_runs)
{
    smoke_run(saku_step, 60);
}

TEST(taru_step_runs)
{
    smoke_run(taru_step, 60);
}

TEST(hako_step_runs)
{
    smoke_run(hako_step, 60);
}

TEST(gbox_step_runs)
{
    smoke_run(gbox_step, 60);
}

TEST(gomi_b_step_runs)
{
    smoke_run(gomi_b_step, 60);
}

TEST(gomi_r_step_runs)
{
    smoke_run(gomi_r_step, 60);
}

TEST(rlt_step_runs)
{
    smoke_run(rlt_step, 60);
}

TEST(yukh_step_runs)
{
    smoke_run(yukh_step, 60);
}

TEST(rlti_step_runs)
{
    smoke_run(rlti_step, 60);
}

TEST(kb_b_step_runs)
{
    smoke_run(kb_b_step, 60);
}

TEST(kb_r_step_runs)
{
    smoke_run(kb_r_step, 60);
}

TEST(kb_1_step_runs)
{
    smoke_run(kb_1_step, 60);
}

TEST(kb_2_step_runs)
{
    smoke_run(kb_2_step, 60);
}

TEST(kb_3_step_runs)
{
    smoke_run(kb_3_step, 60);
}

TEST(kb_4_step_runs)
{
    smoke_run(kb_4_step, 60);
}

TEST(tdenki_step_runs)
{
    smoke_run(tdenki_step, 60);
}

TEST(sdfuti_r_step_runs)
{
    smoke_run(sdfuti_r_step, 60);
}

TEST(sdfuti_b_step_runs)
{
    smoke_run(sdfuti_b_step, 60);
}

TEST(map2f_step_runs)
{
    smoke_run(map2f_step, 60);
}

TEST(cfo_step_runs)
{
    smoke_run(cfo_step, 60);
}

TEST(mizu_a_step_runs)
{
    smoke_run(mizu_a_step, 60);
}

TEST(mizu_b_step_runs)
{
    smoke_run(mizu_b_step, 60);
}

TEST(sy_a_step_runs)
{
    smoke_run(sy_a_step, 60);
}

TEST(sy_b_step_runs)
{
    smoke_run(sy_b_step, 60);
}

TEST(shwrl_step_runs)
{
    smoke_run(shwrl_step, 60);
}

TEST(shwhd_step_runs)
{
    smoke_run(shwhd_step, 60);
}

TEST(neokab_step_runs)
{
    smoke_run(neokab_step, 60);
}
