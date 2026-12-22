/* modules/stg00/mole.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg00/mole.c"

#include "src/smoke/smoke.h"

TEST(mole_step_runs)
{
    smoke_run(mole_step, 60);
}

TEST(mole_score_done_runs)
{
    smoke_boot();
    mole_score_done();
    smoke_frames(60);
}
