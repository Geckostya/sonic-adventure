/* modules/stg08/big_bone.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "stg08/big_bone.c"

#include "src/smoke/smoke.h"

TEST(big_bone_step_runs)
{
    fault_zeros = 1;
    smoke_run(big_bone_step, 60);
}
