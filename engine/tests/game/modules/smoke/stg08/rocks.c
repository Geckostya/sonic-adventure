/* modules/stg08/rocks.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/rocks.c"

#include "src/smoke/smoke.h"

TEST(icicle_rock_step_runs)
{
    smoke_run(icicle_rock_step, 60);
}

TEST(rock_4m_step_runs)
{
    smoke_run(rock_4m_step, 60);
}

TEST(rock_5m_step_runs)
{
    smoke_run(rock_5m_step, 60);
}

TEST(rock_6m_step_runs)
{
    smoke_run(rock_6m_step, 60);
}
