/* modules/stg05/bones.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg05/bones.c"

#include "src/smoke/smoke.h"

TEST(bone_head_step_runs)
{
    smoke_run(bone_head_step, 60);
}

TEST(bone_stick_step_runs)
{
    smoke_run(bone_stick_step, 60);
}
