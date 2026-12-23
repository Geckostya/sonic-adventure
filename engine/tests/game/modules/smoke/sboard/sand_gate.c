/* modules/sboard/sand_gate.c smoke: each exported function, a task function as a placed
 * root step, any other called with zeros, then its tasks run */
#include "check.h"

#include "sboard/sand_gate.c"

#include "src/smoke/smoke.h"

TEST(sand_gate_step_runs)
{
    smoke_run(sand_gate_step, 60);
}
