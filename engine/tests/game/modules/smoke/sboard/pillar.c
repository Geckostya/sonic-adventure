/* modules/sboard/pillar.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/pillar.c"

#include "src/smoke/smoke.h"

TEST(pillar_s_step_runs)
{
    smoke_run(pillar_s_step, 60);
}

TEST(pillar_m_step_runs)
{
    smoke_run(pillar_m_step, 60);
}

TEST(pillar_l_step_runs)
{
    smoke_run(pillar_l_step, 60);
}
