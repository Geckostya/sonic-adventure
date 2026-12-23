/* modules/sboard/sunaboard.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sunaboard.c"

#include "src/smoke/smoke.h"

TEST(sunaboard_step_runs)
{
    smoke_run(sunaboard_step, 60);
}
