/* modules/stg06/hatch.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "src/smoke/wide.h"

#include "stg06/hatch.c"

#include "src/smoke/smoke.h"

TEST(hatch_piece_8_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_8_step, 60);
}

TEST(hatch_piece_0_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_0_step, 60);
}

TEST(hatch_piece_1_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_1_step, 60);
}

TEST(hatch_piece_2_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_2_step, 60);
}

TEST(hatch_piece_3_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_3_step, 60);
}

TEST(hatch_piece_4_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_4_step, 60);
}

TEST(hatch_piece_5_step_runs)
{
    fault_zeros = 1;
    smoke_run(hatch_piece_5_step, 60);
}

TEST(hatches_step_runs)
{
    smoke_run(hatches_step, 60);
}
